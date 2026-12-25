<div align="center">

# Piercer Rich Presence (GTA VI)

**Plugin de Discord Rich Presence sem dependências externas + simulador standalone para Grand Theft Auto VI (modo história no PC).**

`C++17` · `Windows x64` · `ViceHook SDK` · `Discord IPC` · `VODKA` · `VIctory` · `Darner` · `larp` · `LarpCity`

[Read in English](README.md) · [Changelog](CHANGELOG.md) · [Licença](LICENSE.md)

</div>

---

## Visão geral

O `piercer_richpresence_gtavi` oferece **dois modos de operação** a partir de uma única base em C++17:

1. **Plugin in-game (`piercer_richpresence_gtavi.asi`)** — integra-se via camada ViceHook, lê o estado do jogador a 1 Hz (com *latch* por frame para tiros e combate corpo a corpo não serem perdidos), consulta o perfil criminal real diretamente do jogo e publica atualizações pelo pipe IPC local do Discord.
2. **Simulador standalone (`build/simulator.exe`)** — funciona sem precisar ter o jogo instalado, alternando de forma suave entre as 1.144 zonas de Leonida, níveis de procurado, velocidades, estados de combate e protagonistas.

Ambos os modos compartilham o mesmo motor de configuração (`src/presence.h`), transporte IPC não-bloqueante (`src/discord_ipc.h`) e *hot-reload* automático do `.ini` a cada 3 segundos.

---

## Arquitetura

```mermaid
flowchart LR
    Game["Runtime do GTA VI\n(VODKA / VIctory / Darner / larp)"] --> Hook["Bridge ViceHook\n(src/plugin.cpp)"]
    Sim["Simulador Standalone\n(tools/simulator.cpp)"] --> Core
    Hook --> Core["Núcleo de Lógica Pura\n(src/presence.h + src/zones.h)"]
    Config["piercer_richpresence_gtavi.ini\n(UTF-8, hot-reload automático)"] --> Core
    Core --> IPC["Cliente IPC Não-Bloqueante\n(src/discord_ipc.h)"]
    IPC --> Pipe["\\\\.\\pipe\\discord-ipc-0..9"]
    Pipe --> Discord["Discord Desktop Client"]
```

### Decisões de engenharia

- **Zero dependências externas de runtime:** compilado estaticamente (`-static-libgcc -static-libstdc++`); o `.asi` importa apenas `KERNEL32.dll`, `msvcrt.dll` e `ViceHook.dll`.
- **IPC não-bloqueante em thread única:** usa `PeekNamedPipe` antes de cada leitura — sem threads extras e sem travar o loop de scripts do jogo.
- **Respeito ao rate limit do Discord:** limita envios de `SET_ACTIVITY` a `update_interval` (padrão `5s`, faixa `5–60s`), dentro do limite de 5 atualizações / 20s do Discord, e ignora payloads JSON duplicados.
- **Hot-reload sem reiniciar:** verifica `ftLastWriteTime` do arquivo a cada `3s` e relê o `.ini` em UTF-8 (removendo BOM, aspas e espaços extras).
- **Reconexão resiliente:** limpa erros antigos ao receber `READY`, responde `PING` (`op=3`) com `PONG` (`op=4`) e tenta reconectar a cada `15s` no jogo (`5s` no simulador).

---

## Natives do Jogo & Fontes de Dados

| Finalidade | Native / Fonte | Amostragem |
|---|---|---|
| Proteção de tela de loading | `DLC::GET_IS_LOADING_SCREEN_ACTIVE` | Por frame |
| Handle do ped do jogador | `PLAYER::PLAYER_PED_ID` | Por frame |
| Latch de combate | `PED::IS_PED_SHOOTING`, `PED::IS_PED_IN_MELEE_COMBAT` | Por frame (OR-latch) |
| Hash do protagonista | `PLAYER::VI_GET_PLAYER_CHARACTER_HASH` | 1 Hz |
| Nível de procurado | `PLAYER::GET_PLAYER_WANTED_LEVEL` | 1 Hz |
| Coordenadas no mapa | `ENTITY::GET_ENTITY_COORDS` | 1 Hz (mais próxima entre 1.144 zonas) |
| Velocidade (`m/s` → `km/h`) | `ENTITY::GET_ENTITY_SPEED` | 1 Hz (limitada `0–200 m/s`) |
| Estado de vida / água | `ENTITY::IS_ENTITY_DEAD`, `ENTITY::IS_ENTITY_IN_WATER` | 1 Hz |
| Tier do perfil criminal | `PLAYER::_0x6FD083FFCF8D1155` | 1 Hz (tenta escopo do stat se retornar `6`) |

> **Tabela do perfil criminal (`data.rpf`):** `4 = Professional`, `3 = Hardened`, `2 = Violent`, `1 = Sadistic`, `7 / 0 = Psycho`, `5 = Irredeemable`. O retorno `6` indica ausência de tier para a chave consultada; o plugin tenta o escopo do protagonista (`0xB3634B85` para Lucia, `0x25350E5C` para Jason) e cai automaticamente para `ProfileEstimate` caso indisponível.

---

## Início Rápido

### Opção A — Menu em 1 clique (recomendado)

Execute **`start.bat`** na raiz do repositório:

| Opção | Ação |
|---|---|
| `[1]` | Executa `scripts/install.bat` — detecta automaticamente as pastas `mods` de **VODKA**, **VIctory**, **Darner**, **larp** e **LarpCity** (instala em um, em todos ou em caminho personalizado) |
| `[2]` | Inicia o modo simulado (`build/simulator.exe`) — não precisa ter o jogo |
| `[3]` | Envia um card de teste por 20s no Discord (`scripts/test_discord.bat`) |
| `[4]` | Recompila os binários e roda os testes unitários (`scripts/build.bat`) |

### Opção B — Instalação manual

1. Copie `build/piercer_richpresence_gtavi.asi` para a pasta `mods` do seu runner:
   - VODKA: `<pasta-vodka>\mods\` ou `%LOCALAPPDATA%\VODKA\mods\`
   - VIctory: `%LOCALAPPDATA%\victory\mods\`
   - Darner: `%LOCALAPPDATA%\darner\mods\`
   - larp / LarpCity: `%LOCALAPPDATA%\larp\mods\`, `%LOCALAPPDATA%\LarpCity\mods\` ou `%LARP_MODS_DIR%`
2. Opcionalmente copie `config/piercer_richpresence_gtavi.pt-BR.ini` (ou `.en.ini`) ao lado do `.asi` como `piercer_richpresence_gtavi.ini`. Se omitido, o plugin cria um `.ini` padrão automaticamente.
3. Abra o Discord e inicie o jogo.

---

## Referência de Configuração

Salvo em **UTF-8** ao lado do `.asi` (ou ao lado de `simulator.exe`). Alterações entram em vigor em até `3s`.

### Variáveis (placeholders)

| Variável | Saída | Exemplo |
|---|---|---|
| `{character}` | Nome do protagonista | `Lucia` / `Jason` |
| `{zone}` | Área mais próxima + cidade/condado | `Little Cuba, Vice City` |
| `{wanted}` | Texto de procurado formatado | `Procurado ★★★☆☆` / `Sem estrelas` |
| `{stars}` | Barra de estrelas Unicode | `★★★☆☆` |
| `{level}` | Número inteiro de estrelas | `3` |
| `{profile}` | Nome do tier (ou template `estimated`) | `Violento` |
| `{speed}` | Velocidade arredondada em `km/h` | `92` |
| `{status}` | Estado de maior prioridade | `Eliminado`, `Em combate`, `Fugindo da polícia`, `Na água`, `92 km/h`, `Em movimento`, `Explorando` |

Separadores soltos (`·`, `|`, `—`, `-`) são removidos automaticamente quando alguma seção é ocultada. Todos os textos são truncados respeitando **fronteiras UTF-8** para atender ao limite de 128 bytes do Discord.

### Seções

| Seção | Chaves e padrões |
|---|---|
| `[discord]` | `client_id` — opcional; deixe vazio para usar o Application ID padrão embutido (`1585810306649694210`), ou informe o seu |
| `[text]` | `details`, `state`, `wanted_some`, `wanted_none`, `max_stars` (`1–10`), `loading`, `jason`, `lucia`, `other`, `offshore`, `profile_hover`, `estimated`, `status_*` |
| `[criminal_profile]` | `tier_0..5`, `read` (`1` nativo / `0` estimado), `value_0..5` |
| `[images]` | `logo`, `logo_text` (padrão `discord.gg/framezerodevelopment`), `profile_0..5` |
| `[buttons]` | `label_1` (`Discord`), `url_1` (`https://discord.gg/framezerodevelopment`), `label_2` (`Site`), `url_2` (`https://framezero.store`) — deixe o label vazio para ocultar; aceita apenas `http://` ou `https://` |
| `[show]` | `zone`, `wanted`, `profile`, `elapsed` (`1` / `0`) |
| `[options]` | `update_interval` (`5–60`), `clear_on_loading` (`0` / `1`), `notify_on_connect` (`0` / `1`) |
| `[simulator]` | `interval_min` (`5–600`), `interval_max` (`5–600`), `random_order` (`1` / `0`) |

> **Nota da UI do Discord:** botões clicáveis de Rich Presence não aparecem como clicáveis no seu **próprio** perfil — outras pessoas que abrirem seu perfil veem e conseguem clicar normalmente.

---

## Build & Testes

### MinGW-w64 (`g++` — zero DLLs extras)

```bat
scripts\build.bat
```

Saídas em `build/`:
- `piercer_richpresence_gtavi.asi` — plugin ViceHook (`x64`)
- `simulator.exe` — simulador standalone
- `rpc_test.exe` — CLI de preview rápido (`rpc_test.exe [ini_path] [segundos] [tier]`)
- `presence_test.exe` — suíte de testes unitários cobrindo parse de `.ini`, BOM/aspas, padrões, mapeamento de tiers, limpeza de separadores UTF-8, status por velocidade, validação de botões e `clear_on_loading`

### CMake (Visual Studio / Ninja)

```bat
cmake -S . -B build-cmake -A x64
cmake --build build-cmake --config Release
build-cmake\Release\presence_test.exe
```

---

## Estrutura do Projeto

```text
piercer_richpresence_gtavi/
├── build/                              # Binários compilados (gitignored)
├── config/
│   ├── piercer_richpresence_gtavi.en.ini
│   └── piercer_richpresence_gtavi.pt-BR.ini
├── scripts/
│   ├── build.bat                       # Build MinGW + execução de testes
│   ├── install.bat                     # Instalador multi-runner
│   └── test_discord.bat                # Preview de 20s no Discord
├── SDK/                                # Headers, import lib e licenças do ViceHook
├── src/
│   ├── discord_ipc.h                   # Cliente IPC não-bloqueante (named pipe)
│   ├── plugin.cpp                      # Entry point ViceHook e loop 1 Hz
│   ├── presence.h                      # Lógica pura de config, templates, JSON e estimativa
│   └── zones.h                         # 1.144 zonas do mapa de Leonida
├── tests/
│   └── presence_test.cpp               # Testes unitários standalone
├── tools/
│   ├── rpc_test.cpp                    # Utilitário CLI de preview
│   └── simulator.cpp                   # Simulador standalone suave
├── .gitignore
├── CHANGELOG.md
├── CMakeLists.txt
├── LICENSE                             # Texto completo da GNU GPL v3.0
├── LICENSE.md                          # Créditos e avisos de terceiros
├── README.md                           # Documentação em inglês
├── README.pt-BR.md                     # Documentação em português (BR)
└── start.bat                           # Menu unificado em 1 clique
```

---

## Diagnóstico / Troubleshooting

| Sintoma | Causa / Solução |
|---|---|
| Card não aparece no Discord | Ative **Configurações do Usuário → Privacidade de Atividade → Compartilhar suas atividades detectadas com outras pessoas**. Confira se Discord e jogo estão no mesmo nível de permissão (Admin vs padrão). |
| `Discord is not running` | Abra o Discord Desktop (a versão de navegador não expõe `\\.\pipe\discord-ipc-*`). |
| Botões não aparecem | O Discord oculta botões de Rich Presence no seu próprio perfil; teste olhando de outra conta ou peça para um amigo conferir. |
| `ViceHook.log` não existe | Builds mais recentes de VODKA/VISE registram em `vise.log` — filtre por `piercer_richpresence_gtavi` ou `ViceHook`. |
| Card duplicado / piscando | Garanta que exista apenas um `.asi` de Rich Presence ativo na pasta `mods`. |
| Perfil sempre `(estimated)` | Comportamento esperado ao usar modelo que não seja Jason/Lucia, `read = 0`, ou quando a native `0x6FD083FFCF8D1155` retornar `6`. |
| Imagens demoram a aparecer | O Discord faz proxy de URLs externas na primeira busca. Subir os assets em **Rich Presence → Art Assets** no Discord Developer Portal torna o carregamento instantâneo. |

---

## Segurança & Privacidade

- Apenas o **Application ID** público (`client_id`) é usado — **nunca** inclua `Client Secret` ou `Bot Token`.
- O plugin não abre conexões de rede; toda comunicação ocorre localmente em `\\.\pipe\discord-ipc-0..9`.
- O `.gitignore` mantém `build/` e o `piercer_richpresence_gtavi.ini` local fora do repositório.

---

## Suporte

Discord: **[discord.gg/framezerodevelopment](https://discord.gg/framezerodevelopment)** · Loja: [framezero.store](https://framezero.store/) · [GitHub](https://github.com/PIERCER13) · [YouTube](https://www.youtube.com/@framezerodevelopment) · [Instagram](https://www.instagram.com/framezerodevelopment) · [TikTok](https://www.tiktok.com/@framezerodevelopment)

## Licença

Distribuído sob a **GNU General Public License v3.0 ou posterior**. Veja [LICENSE.md](LICENSE.md) e [LICENSE](LICENSE) para atribuições completas e avisos de terceiros.
