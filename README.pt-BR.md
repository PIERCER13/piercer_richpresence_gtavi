<div align="center">

# Piercer Rich Presence (GTA VI)

**Discord Rich Presence para GTA VI no PC — funciona dentro do jogo via ViceHook ou no modo simulado sem precisar do jogo.**

`C++17` · `x64` · `VODKA` · `VIctory` · `Darner` · `larp` · `LarpCity`

[English](README.md) · [Licença](LICENSE.md)

</div>

---

Fiz isso porque configurar Rich Presence não deveria exigir 10 passos nem criar um app próprio no Discord. Jogou na pasta, abriu o Discord, funcionou.

Vem com **os 2 modos** no mesmo projeto:
- **Plugin in-game (`piercer_richpresence_gtavi.asi`)** — lê personagem, zona (1.144 áreas de Leonida), estrelas, velocidade, combate/água e perfil criminal direto do jogo.
- **Simulador (`build/simulator.exe`)** — não tá com o jogo aberto (ou instalado)? Roda standalone e vai trocando zonas, personagens, estrelas, velocidade e perfil sozinho de forma realista.

Sem DLL extra. Importa só `KERNEL32.dll`, `msvcrt.dll` e `ViceHook.dll`.

## Como usar

É só abrir o **`start.bat`**:

- `[1]` Instalar em **VODKA**, **VIctory**, **Darner**, **larp** ou **LarpCity** (detecta automático)
- `[2]` Rodar simulador (console, rotas por zonas vizinhas + relógio simulado)
- `[3]` Rodar simulador na **bandeja do sistema** (`--tray`, fica perto do relógio com Pausar / Próxima / Abrir `.ini` / Sair)
- `[4]` Editor visual do `.ini` com **preview ao vivo** do card
- `[5]` Aplicar preset pronto (`Clean` / `Roleplay` / `Full`)
- `[6]` Ligar/desligar **iniciar com o Windows** (no Tray)
- `[7]` Testar card no Discord por 20s
- `[8]` Checar atualização no GitHub Releases
- `[9]` Desinstalar dos runners
- `[B]` Recompilar tudo + rodar testes

Ou manual: copie `build/piercer_richpresence_gtavi.asi` para a pasta `mods\` do seu runner. Se não tiver `.ini` do lado, ele cria um padrão sozinho ao abrir.

## Opções do simulador

Dá pra passar flags direto no `build/simulator.exe` se quiser travar algum valor:

```bat
build\simulator.exe piercer_richpresence_gtavi.ini --character lucia --wanted 3 --interval 20
build\simulator.exe --once
```

| Flag | O que faz |
|---|---|
| `--tray` / `--silent` | Roda escondido na bandeja do Windows (clique direito: Pausar, Próxima cena, Abrir `.ini`, Sair) |
| `--character jason\|lucia` | Trava o personagem |
| `--wanted 0..5` | Trava as estrelas |
| `--profile 0..5` | Trava o tier do perfil criminal |
| `--interval <seg>` | Intervalo fixo entre trocas (5–600s) |
| `--once` | Envia um único status e fecha |

## Config (`piercer_richpresence_gtavi.ini`)

Salve em UTF-8 ao lado do `.asi` (ou do `simulator.exe`). Recarrega sozinho em até 3 segundos — sem reiniciar nada.

Templates em `config/` (`pt-BR` e `en`).

**Variáveis:** `{character}`, `{zone}`, `{wanted}`, `{stars}`, `{level}`, `{profile}`, `{speed}`, `{status}`, `{time}`.

Campos desativados limpam separadores sobrando (`·`, `|`, `—`, `-`) sozinhos e respeitam o limite de tamanho em UTF-8.

| Seção | Detalhes |
|---|---|
| `[general]` | `language = auto` (`en`, `pt-BR`, `es`, `fr`, `de`, `it`, `pl`, `ru`) — detecta o idioma do Windows automaticamente; chaves em `[text]` têm prioridade |
| `[discord]` | Deixe `client_id` vazio para usar o padrão embutido (`1585810306649694210`), ou coloque o seu |
| `[text]` | Linhas do card, `details_url`/`state_url` (links clicáveis), nomes, loading, estrelas e textos de `{status}` |
| `[criminal_profile]` | Nomes dos tiers (`0..5`), leitura nativa (`read = 1`), mapa de valores do jogo |
| `[images]` | Logo grande, hover (`Grand Theft Auto VI`), `logo_url`/`small_url` (links clicáveis pro Discord) e ícones (`0..5`) |
| `[buttons]` | Padrão `Discord` (`https://discord.gg/framezerodevelopment`) e `Site` (`https://framezero.store`). Deixe o label vazio para esconder |
| `[show]` | Liga/desliga `zone`, `wanted`, `profile`, `elapsed` |
| `[options]` | `update_interval` (5–60s), `clear_on_loading`, `notify_on_connect` |
| `[simulator]` | `interval_min`, `interval_max`, `random_order` |

> Obs: o Discord nunca mostra botões clicáveis no seu próprio perfil — só quem abre seu perfil vê e consegue clicar.

## Por baixo dos panos

- IPC local não-bloqueante em thread única via `\\.\pipe\discord-ipc-0..9` (`PeekNamedPipe`, responde `PING`/`PONG`, reconecta a cada 15s no jogo / 5s no simulador).
- Respeita rate limit do Discord (`update_interval`, padrão `5s`) e não reenvia payload idêntico.
- Combate (`IS_PED_SHOOTING`, `IS_PED_IN_MELEE_COMBAT`) é capturado a cada frame pra não perder tiro rápido entre ciclos de 1s.
- Perfil criminal lê a native `0x6FD083FFCF8D1155` (tenta o escopo do stat se vier `6` e cai pra estimativa se não mapear).

## Build

MinGW-w64 (`scripts\build.bat`):
```bat
scripts\build.bat
```

CMake (Visual Studio / Ninja):
```bat
cmake -S . -B C:\b\prp -A x64
cmake --build C:\b\prp --config Release
C:\b\prp\Release\presence_test.exe
```

O GitHub Actions já compila e roda o `presence_test.exe` em todo push (`.github/workflows/build.yml`).

## Estrutura

```text
config/     templates .ini (pt-BR e en)
scripts/    build.bat, install.bat, uninstall.bat, test_discord.bat
SDK/        ViceHook SDK
src/        plugin.cpp, presence.h, discord_ipc.h, zones.h
tests/      presence_test.cpp
tools/      rpc_test.cpp, simulator.cpp
start.bat   menu em 1 clique
```

## Problemas comuns

- **Não aparece no Discord:** ative *Configurações do Usuário → Privacidade de Atividade → Compartilhar suas atividades detectadas com outras pessoas*, e garanta que Discord e jogo rodem no mesmo nível de permissão.
- **Cadê o `ViceHook.log`?** Nas builds novas de VODKA/VISE o log sai em `vise.log` (procure por `piercer_richpresence_gtavi`).
- **Sempre em `(estimated)`:** normal quando usa outro modelo ou quando o jogo retorna `6` na native de perfil.
- **Imagens demorando:** links externos levam alguns segundos pro Discord cachear; veja [docs/ART_ASSETS.md](docs/ART_ASSETS.md) para subir direto no seu App do Discord Developer Portal.

## Links

Discord: **[discord.gg/framezerodevelopment](https://discord.gg/framezerodevelopment)** · Loja: [framezero.store](https://framezero.store/) · [GitHub](https://github.com/PIERCER13) · [YouTube](https://www.youtube.com/@framezerodevelopment) · [Instagram](https://www.instagram.com/framezerodevelopment) · [TikTok](https://www.tiktok.com/@framezerodevelopment)

## Licença

GPL v3 ou posterior — veja [LICENSE.md](LICENSE.md) e [LICENSE](LICENSE).
