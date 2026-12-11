[<- indice](./index.md)

## 1. test su PC

### Arch Build System

Disponendo di un sistema Arch Linux, mi sono compilato il kernel usanto l'[Arch
build system](https://wiki.archlinux.org/title/Kernel/Arch_build_system), che
consente di generare comodamente anche un pacchetto d'installazione utilizzabile
tramite il package manager della distribuzione.

In ogni caso, un qualsiasi kernel con `CONFIG_MEM_ALLOC_PROFILING` abilitato può
essere usato per riprodurre i test.

Lascio un link al repository con le modifiche effettuate: [Linux Mem
Profiling](https://github.com/LorenzoMugna/linux-mem-profiling)

L'unica modifica alla configurazione è stata appunto quella di aggiungere `CONFIG_MEM_ALLOC_PROFILING`:

```
$ git diff main..mugnaioli/memory-profiling -- config.x86_64

diff --git a/config.x86_64 b/config.x86_64
index 7dd7a3a..d9607b0 100644
--- a/config.x86_64
+++ b/config.x86_64
@@ -12477,7 +12477,7 @@ CONFIG_PTDUMP=y
 CONFIG_HAVE_DEBUG_KMEMLEAK=y
 # CONFIG_DEBUG_KMEMLEAK is not set
 # CONFIG_PER_VMA_LOCK_STATS is not set
-# CONFIG_MEM_ALLOC_PROFILING is not set
+CONFIG_MEM_ALLOC_PROFILING=y
 # CONFIG_DEBUG_OBJECTS is not set
 CONFIG_SHRINKER_DEBUG=y
 # CONFIG_DEBUG_STACK_USAGE is not set
```

### Script acquisizione dati

Ho generato uno script per aquisire dati da `/proc/allocinfo`, si trova in
`./scripts/log-allocinfo`. Scrive in formato csv (la frequenza è piuttosto bassa,
non riesce a sostenere il target di 10Hz ma ottiene campioni a circa 3Hz. Questa è una delle principali limitazioni del lavoro attuale e ci lavorerò riscrivendo il programma in un altro linguaggio, potenzialmente facendo un modulo kernel che esponga una stream di dati csv), le entry presenti in
`/proc/allocinfo`, corredandole con il timestamp di acquisizione.

È possibile impostare un filtro sulle funzioni loggate passando un'espressione
regolare, che è l'unico parametro posizionale dello script `log-allocinfo`, anche se per completezza è preferibile utilizzare filtri in fase di analisi dei dati.

Specie se non si imposta un filtro, è consigliabile far passare l'output attraverso un compressore dati. Il comando di acquisizione utilizzato è:

```sh
log-allocinfo | (trap '' SIGINT; gzip -9 -c > file.csv.gz)
```

con flag `-9` opzionale ma consigliato e `trap '' SIGINT` per lasciar terminare
correttamente la scrittura del file compresso.

### Script visualizzazione dati

Per visualizzare i dati ho utilizzato uno script python (`plot-allocinfo`)
basato su `matplotlib`, che visualizza l'andamento delle allocazioni attive,
raggruppate per `<tag info>`.

Il file compara un file di baseline (registrazione del sistema mentre non viene
fatto nulla, si veda [1.1. misurazione rumore](./1-1-misurazione-rumore.md))
e aggiunge un tag solo se è _rilevante_. La definizione di _rilevante_ è: 

$$max_{t}\ \text{live-allocs-size}_\text{test}(t) > 5 \cdot max_{t}\
    \text{live-allocs-size}_\text{baseline}(t)$$

Ovvero: per ogni tag viene comparata la massima dimensione di allocazioni attive
simultaneamente durante la fase di misurazione della baseline con lo stesso
valore registrato durante la fase del test vero e proprio. Se il valore in fase
di test risulta almeno 5 volte maggiore dello stesso valore di baseline il tag è considerato _rilevante_ e viene aggiunto al grafico.

Dipendenze Python: `gzip`,`matplotlib`, `argparse`.
