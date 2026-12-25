<div align="center">

# Piercer Rich Presence (GTA VI)

**Discord Rich Presence para Grand Theft Auto VI (Modo História no PC) com zona, estrelas de procurado, perfil criminal, velocidade, status e recarga automática de config.**

VODKA · VIctory · Darner · larp · LarpCity · ViceHook · Windows x64

[Read in English](README.md)

</div>

---

## O que faz

Mostra um card dinâmico e personalizável no seu perfil do Discord enquanto você joga o modo história do GTA VI pelo VODKA / ViceHook, sem dependências extras e com instalação em 1 clique.

| Área | O que entrega |
|---|---|
| **Dados ao vivo** | Personagem (`Jason` / `Lucia`), zona mais próxima entre as 1.144 áreas de Leonida, estrelas de procurado, velocidade (`km/h`) e status dinâmico |
| **Perfil criminal** | Lê o tier real do jogo (Profissional a Irrecuperável) pela native `0x6FD083FFCF8D1155`, com fallback automático para estimativa |
| **Ícones da HUD e hover** | Logo oficial do GTA VI (ao passar o mouse mostra `discord.gg/framezerodevelopment`) e rosto do perfil criminal na imagem pequena |
| **2 modos em 1 sistema** | Modo real dentro do jogo (`.asi` para VODKA/ViceHook) **e** Modo Simulado standalone (`start.bat` → opção `2`) para quem não tem o jogo |
| **Hot-reload automático** | Salvou o `piercer_richpresence_gtavi.ini`, o jogo aplica sozinho em até 3 segundos, sem reiniciar |
| **Config automática** | Gera um `.ini` padrão em UTF-8 automaticamente caso não exista ao lado do `.asi` |
| **Pronto para usar** | `client_id` padrão embutido — funciona sem precisar criar app no Discord (quem quiser pode trocar no `.ini`) |
| **Botões no Discord** | Botões padrão (`Discord` e `Site`), editáveis ou removíveis em `[buttons]` |
| **Reconexão segura** | Pipe IPC local não-bloqueante, limpa erros antigos ao reconectar e tenta novamente a cada 15 segundos |
| **Ferramentas em 1 clique** | Inclui `start.bat`, `install.bat`, `test_discord.bat` e `build.bat` |
| **Idiomas** | Template padrão em Português (BR) e template em Inglês em `examples/` |

## Requisitos

| Requisito | Observação |
|---|---|
| Grand Theft Auto VI (modo história PC) | Executado via launcher VODKA ou outra camada compatível com ViceHook |
| ViceHook `0.12.0` ou superior | Já incluso nas instalações padrão do VODKA |
| Aplicativo Discord Desktop | Aberto no mesmo nível de permissão do jogo |
| Discord Application ID | Criado gratuitamente em [discord.com/developers/applications](https://discord.com/developers/applications) |

Não precisa de DLLs extras nem pacote VC++ (`KERNEL32.dll`, `msvcrt.dll` e `ViceHook.dll` apenas).

## Instalação

1. Crie uma aplicação em [discord.com/developers/applications](https://discord.com/developers/applications) com o nome `Grand Theft Auto VI` e copie o **Application ID**.
2. Execute o **`install.bat`** (ou abra o **`start.bat`** e escolha a opção `1`):
   - Detecta automaticamente as pastas `mods` do **VODKA**, **VIctory**, **Darner**, **larp** e **LarpCity** (ou permite escolher um caminho personalizado / instalar em todos de uma vez).
   - Copia `piercer_richpresence_gtavi.asi` e `piercer_richpresence_gtavi.ini`.
   - Opcionalmente exibe um card de teste por 15 segundos no seu Discord para validar o ID.
3. Abra `piercer_richpresence_gtavi.ini` dentro da pasta `mods` e confirme o `client_id` em `[discord]`.
4. Deixe o Discord aberto e inicie o GTA VI pelo VODKA.

## Configuração

Todas as opções ficam em `piercer_richpresence_gtavi.ini` (UTF-8) ao lado do `piercer_richpresence_gtavi.asi`. Ao salvar, o plugin recarrega sozinho dentro do jogo.

Templates prontos:
- `config/piercer_richpresence_gtavi.pt-BR.ini` (Português BR)
- `config/piercer_richpresence_gtavi.en.ini` (Inglês)

### Variáveis (placeholders)

| Variável | Descrição | Exemplo |
|---|---|---|
| `{character}` | Personagem atual | `Lucia` / `Jason` |
| `{zone}` | Área mais próxima em Leonida | `Little Cuba, Vice City` |
| `{wanted}` | Texto de procurado | `Procurado ★★★☆☆` / `Sem estrelas` |
| `{stars}` | Barra de estrelas | `★★★☆☆` |
| `{level}` | Número de estrelas | `3` |
| `{profile}` | Tier do perfil criminal | `Violento` |
| `{speed}` | Velocidade atual em km/h | `92` |
| `{status}` | Status dinâmico | `Explorando`, `Em combate`, `Fugindo da polícia`, `Na água`, `Eliminado`, `92 km/h` |

### Seções principais

| Seção | Chaves |
|---|---|
| `[discord]` | `client_id` (aspas e espaços são removidos automaticamente) |
| `[text]` | `details`, `state`, `wanted_some`, `wanted_none`, `max_stars`, `loading`, `jason`, `lucia`, `other`, `offshore`, `profile_hover`, `estimated`, `status_*` |
| `[criminal_profile]` | `tier_0..5`, `read` (`1` nativo / `0` estimado), `value_0..5` |
| `[images]` | `logo`, `logo_text`, `profile_0..5` |
| `[buttons]` | `label_1`, `url_1`, `label_2`, `url_2` (opcional, `http://` ou `https://`) |
| `[show]` | `zone`, `wanted`, `profile`, `elapsed` (`1` mostra / `0` oculta) |
| `[options]` | `update_interval` (5–60s), `clear_on_loading` (`0`/`1`), `notify_on_connect` (`0`/`1`) |
| `[simulator]` | `interval_min` (5–600s), `interval_max` (5–600s), `random_order` (`1`/`0`) |

## Scripts e ferramentas

| Arquivo | O que faz |
|---|---|
| `start.bat` | **Menu principal em 1 clique**: escolha entre instalar no jogo real (`1`), modo simulado sem o jogo (`2`), teste rápido (`3`) ou recompilar (`4`) |
| `install.bat` | Detecta as pastas `mods` de VODKA / VIctory / Darner / larp / LarpCity (ou caminho personalizado), instala `.asi` + `.ini` e testa no Discord |
| `test_discord.bat` | Envia um card de exemplo ao Discord por 20 segundos sem abrir o jogo |
| `build.bat` | Recompila `piercer_richpresence_gtavi.asi`, `presence_test.exe`, `rpc_test.exe` e `simulator.exe` com `g++` e roda os testes unitários |

## Estrutura do projeto

```text
piercer_richpresence_gtavi/
├── build/                              # .asi compilado e ferramentas de teste (gitignored)
├── config/                             # Templates .ini em EN e PT-BR
├── scripts/                            # build.bat, install.bat, test_discord.bat
├── SDK/                                # ViceHook SDK
├── src/
│   ├── discord_ipc.h                   # Cliente IPC não-bloqueante do Discord
│   ├── plugin.cpp                      # Loop ViceHook e hot-reload automático
│   ├── presence.h                      # Config, variáveis, botões e JSON
│   └── zones.h                         # 1.144 zonas do mapa de Leonida
├── tests/
│   └── presence_test.cpp               # Testes unitários (sem jogo/Discord)
├── tools/
│   ├── rpc_test.cpp                    # Testador standalone do card no Discord
│   └── simulator.cpp                   # Simulador standalone (sem jogo)
├── .gitignore
├── CHANGELOG.md
├── CMakeLists.txt
├── LICENSE
├── LICENSE.md
├── README.md
├── README.pt-BR.md
└── start.bat                           # Ponto de entrada único em 1 clique
```

## Problemas comuns

| Problema | Solução |
|---|---|
| Card não aparece no Discord | Confira **Configurações do Usuário → Privacidade de Atividade → Compartilhar suas atividades detectadas com outras pessoas** |
| `Discord is not running` | Abra o Discord Desktop. Garanta que o Discord e o jogo rodam no mesmo nível de permissão (não abra um como Administrador e o outro não) |
| `client_id` inválido | Copie novamente o **Application ID** no Discord Developer Portal e cole em `[discord]` |
| Não achei o `ViceHook.log` | Nas builds atuais do VODKA/VISE, o log fica em `vise.log` (procure por `piercer_richpresence_gtavi` ou `ViceHook`) |
| Dois cards ou conflito | Deixe apenas um plugin de Rich Presence ativo na pasta `mods` |
| Imagens não aparecem | O Discord pode levar alguns segundos para carregar URLs externas; se algum link mudar, edite `[images]` |

## Suporte

Discord: **[discord.gg/framezerodevelopment](https://discord.gg/framezerodevelopment)** · Loja: [framezero.store](https://framezero.store/) · [GitHub](https://github.com/PIERCER13) · [YouTube](https://www.youtube.com/@framezerodevelopment) · [Instagram](https://www.instagram.com/framezerodevelopment) · [TikTok](https://www.tiktok.com/@framezerodevelopment)

## Licença

Veja [LICENSE.md](LICENSE.md) e [LICENSE](LICENSE). Baseado em [`GTA6RichPresence`](https://github.com/Clovis500c/gta6-rich-presence) de Clovis500c (GPL v3+) e no ViceHook SDK (MIT).
