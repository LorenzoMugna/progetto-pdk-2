# Progetto Programmazione di Kernel II

## Descrizione progetto

Memory profiling...

## Configurazione Kernel

**Modifiche in `.kernel-config` rispetto al default:**

- Abilitato `CONFIG_UEVENT_HELPER`: per la registrazione di misc device
- Abilitato `CONFIG_MEM_ALLOC_PROFILING` e
  `CONFIG_MEM_ALLOC_PROFILING_ENABLED_BY_DEFAULT`: tenere traccia delle
  allocazioni richieste da moduli kernel

## Introduzione al testing
1. Eseguire `download-configure-linux.sh` per scaricare `linux 6.17.7` e
  configurarlo con la configurazione specificata in `.kernel-config`.
2. Far partire la compilazione con `make` dalla cartella `linux-6.17.7` appena
  aggiunta.
  - NOTA: se si è già in possesso della cartella è possibile aggiungerla nella
    root di questo progetto e il download sarà saltato in automatico

Per i test propongo 3 mini-script helper (abilitabili eseguendo il source di
[`scripts/setup.sh`](./scripts/setup.sh)):
- `compile-modules` permette di invocare `makefile -C <cartella-di-linux>
  M=$(pwd)` in maniera più immediata. È possibile passare un argomento target.
  Esempio:
    - `compile-modules compile_commands.json` per abilitare intellisense con LSP
      `clangd` (il mio caso)
    - `compile-modules clean` per pulire i file di compilazione
- `build-tinyfs` comando che aggiunge i file specificati al TinyFS, permettendo
  di inserire moduli kernel. salva il risultato in `/tmp/tinyfs-module.gz`.
  Esempio di utilizzo:
    - Dalla cartella contente un file `.ko`: `build-tinyfs module.ko`.
      Chiaramente funziona con qualunque tipo di file.
- `launch-qemu`: lancia qemu con kernel dentro la cartella kernel

*Curiosità: ho preso l'idea di creare uno script di setup per aggiungere comandi
da ROS, che richiede di eseguire un `source /opt/ros/<distro>/setup.sh`*

## Documentazione

Il report è disponibile in formato markdown in
[`report/index.md`](./report/index.md).


## Varie

- `.clang-format` copiato da quello di Linux per avere codice nei moduli
  coerente con il formato del codice kernel.

- `tinyfs-fast.gz` è il TinyFS fornito dal prof. Abeni con l'attesa ridotta
  all'avvio (di un solo secondo).
