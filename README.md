# Progetto Programmazione di Kernel II

## Descrizione progetto

Esperimenti con gli allocatori di memoria del kernel ed estrazione statistiche
riguardo alle allocazioni fatte quando vari tipi workload (download di file,
compilazione di kernel, calcoli numerici) vengono eseguiti, utilizzando i
meccanismi di profiling della memoria implementati in kernel recenti.

## Testing QEMU 

Su QEMU è stato eseguito un primo test introduttivo. Il kernel utilizzato è linux 6.17.7, configurazione default x86_64 ad eccezione delle seguenti opzioni:

- Abilitato `CONFIG_UEVENT_HELPER`: per la registrazione di misc device
- Abilitato `CONFIG_MEM_ALLOC_PROFILING` e
  `CONFIG_MEM_ALLOC_PROFILING_ENABLED_BY_DEFAULT`: tenere traccia delle
  allocazioni richieste da moduli kernel

Per scaricare il kernel nel caso si voglia fare il test:

1. Eseguire `download-configure-linux.sh` per scaricare `linux 6.17.7` e
  configurarlo con la configurazione specificata in `kernel.config`.
2. Far partire la compilazione con `make` dalla cartella `linux-6.17.7` appena
  aggiunta.
  - NOTA: se si è già in possesso della cartella è possibile aggiungerla nella
    root di questo progetto e il download sarà saltato in automatico

## Script ausiliari 

Per i test propongo dei mini-script ausiliari (abilitabili eseguendo il source
di [`scripts/setup.sh`](./scripts/setup.sh)):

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
- `log-allocinfo` script bash per registrare dati provenienti da
  `/proc/allocinfo` (più informazioni nel [report](./report/index.md))
- `plot-allocinfo` script python che consente di visualizzare i dati, filtrando
  i tag rilevanti (più informazioni nel [report](./report/index.md))

*Curiosità: ho preso l'idea di creare uno script di setup per aggiungere comandi
da ROS, che richiede di eseguire un `source /opt/ros/<distro>/setup.sh`*

## Documentazione

Il report è disponibile in formato markdown in
[`report/index.md`](./report/index.md).


## Varie

- `.clang-format` copiato da quello usato su Linux per avere codice nei moduli
  coerente con il formato del codice kernel.

- `tinyfs-fast.gz` è il TinyFS fornito dal prof. Abeni con l'attesa ridotta
  all'avvio (di un solo secondo invece di 5).
