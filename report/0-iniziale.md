[<- indice](./index.md)

## 0. iniziale

**Modulo: [0-iniziale.c](../esperimenti_qemu/0-iniziale.c)**

**Scopo:** primo test di familiarizzazione con il sistema di profilazione della
memoria. In questo test vengono dimostrate sperimentalmente le basi dello SLUB
allocator e viene verificato il limite all'ordine delle allocazioni del buddy
allocator (ordine 10, 1024 pagine = 4M).

Il modulo `0-iniziale` espone un misc device `/dev/test`, con operazioni di
lettura e scrittura corrispondenti, rispettivamente, a rimozione in testa e
aggiunta in coda ad una lista concatenata (`static LIST_HEAD(allocs)`).

Le allocazioni avvengono alle linee 61, in cui viene allocata una nuova istanza
di `struct my_list_elem`, e 67, in cui viene allocato il buffer di dimensione
corrispondente alla richiesta (`count`).

Comandi iniziali:

```bash
source scripts/setup.sh
cd esperimenti_qemu
compile-modules modules
build-tinyfs 0-iniziale.ko
launch-qemu
```

Dopo aver lanciato QEMU e aver inserito il modulo si può eseguire l'esperimento
vero e proprio. Partiamo osservando `/proc/slabinfo`:

```
# name            <active_objs> <num_objs> <objsize> <objperslab> <pagesperslab> : tunables <limit> <batchcount> <sharedfactor> : slabdata <active_slabs> <num_slabs> <sharedavail>
...
kmalloc-8k            12     12   8192    4    8 : tunables    0    0    0 : slabdata      3      3      0
kmalloc-4k            88     88   4096    8    8 : tunables    0    0    0 : slabdata     11     11      0
kmalloc-2k           168    168   2048    8    4 : tunables    0    0    0 : slabdata     21     21      0
kmalloc-1k           560    560   1024    8    2 : tunables    0    0    0 : slabdata     70     70      0
kmalloc-512          544    544    512    8    1 : tunables    0    0    0 : slabdata     68     68      0
kmalloc-256         1217   1392    256   16    1 : tunables    0    0    0 : slabdata     87     87      0
kmalloc-128          960    960    128   32    1 : tunables    0    0    0 : slabdata     30     30      0
kmalloc-64          1335   1408     64   64    1 : tunables    0    0    0 : slabdata     22     22      0
kmalloc-32          1066   1152     32  128    1 : tunables    0    0    0 : slabdata      9      9      0
kmalloc-16          1274   1280     16  256    1 : tunables    0    0    0 : slabdata      5      5      0
kmalloc-8           1536   1536      8  512    1 : tunables    0    0    0 : slabdata      3      3      0
kmalloc-192         1176   1176    192   21    1 : tunables    0    0    0 : slabdata     56     56      0
kmalloc-96          3969   4200     96   42    1 : tunables    0    0    0 : slabdata    100    100      0
...
```

A ogni chiamata di kmalloc() viene scelta la cache con l’oggetto più piccolo di
dimensione ≥ alla richiesta. Per richieste più grandi di 8k viene invocato il
buddy allocator, che arrotonda all'ordine superiore (8.1k -> 16k, 16.1k -> 32k
...)

- Per svuotare la lista: `cat /dev/test > /dev/null`;
- n byte richiesti con: `dd if=/dev/zero of=/dev/test bs=n count=1`, di modo da
  avere una sola syscall a `write()` (si hanno problemi provando ad utilizzare
  `printf '%*s' n '' > /dev/test`, 4097 byte vengono separati in 2 blocchi: uno
  da 4096 e uno da 1).

```
~ # cat /dev/test > /dev/null
~ # dd if=/dev/zero of=/dev/test bs=1 count=1
1+0 records in
1+0 records out
1 bytes (1B) copied, 0.000329 seconds, 3.0KB/s
~ # grep -E "<size>|0-iniziale" /proc/allocinfo
#     <size>  <calls> <tag info>
           8        1 0-iniziale.c:67 [0_iniziale] func:my_write
          32        1 0-iniziale.c:61 [0_iniziale] func:my_write
...
~ # cat /dev/test > /dev/null
~ # dd if=/dev/zero of=/dev/test bs=4097 count=1
1+0 records in
1+0 records out
4097 bytes (4.0KB) copied, 0.004448 seconds, 899.5KB/s
~ # grep -E "<size>|0-iniziale" /proc/allocinfo
#     <size>  <calls> <tag info>
        8192        1 0-iniziale.c:67 [0_iniziale] func:my_write
          32        1 0-iniziale.c:61 [0_iniziale] func:my_write
~ # cat /dev/test > /dev/null
~ # dd if=/dev/zero of=/dev/test bs=8193 count=1
1+0 records in
1+0 records out
8193 bytes (8.0KB) copied, 0.014161 seconds, 565.0KB/s
~ # grep -E "<size>|0-iniziale" /proc/allocinfo
#     <size>  <calls> <tag info>
       16384        1 0-iniziale.c:67 [0_iniziale] func:my_write
          32        1 0-iniziale.c:61 [0_iniziale] func:my_write
```

| dimensione richiesta | dimensione allocata |
| -------------------- | ------------------- |
| 1                    | 8                   |
| 9                    | 16                  |
| 17                   | 32                  |
| 33                   | 64                  |
| 65                   | 96                  |
| 97                   | 128                 |
| 129                  | 192                 |
| 193                  | 256                 |
| 257                  | 512                 |
| 513                  | 1024                |
| 1025                 | 2048                |
| 2049                 | 4096                |
| 4097                 | 8192                |
| 8193                 | 16384               |
| 16385                | 32768               |
| 32769                | 65536               |
| ...                  | ...                 |

### Allocazione massima

Si riscontrano problemi provando ad allocare più di 4M contigui: questo è dato
dal fatto che il buddy allocator può allocare un massimo di 1024 pagine contigue
in una sola volta (allocazione di ordine 10):

```
~ # dd if=/dev/zero of=/dev/test bs=4M count=1
1+0 records in
1+0 records out
4194304 bytes (4.0MB) copied, 0.011558 seconds, 346.1MB/s
~ # dd if=/dev/zero of=/dev/test bs=4194305 count=1
dd: error writing '/dev/test': Cannot allocate memory
1+0 records in
0+0 records out
```

Codice rilevante `include/linux/mmzone.h`:

```c
/* Free memory management - zoned buddy allocator.  */
#ifndef CONFIG_ARCH_FORCE_MAX_ORDER
#define MAX_PAGE_ORDER 10
#else
#define MAX_PAGE_ORDER CONFIG_ARCH_FORCE_MAX_ORDER
#endif
#define MAX_ORDER_NR_PAGES (1 << MAX_PAGE_ORDER)
```

Su x86 `CONFIG_ARCH_FORCE_MAX_ORDER` non è configurabile [entry di
kernelconfig.io](https://www.kernelconfig.io/CONFIG_ARCH_FORCE_MAX_ORDER?q=ARCH_FORCE&kernelversion=7.3.8&arch=x86),
e `MAX_PAGE_ORDER` va al default di 10, impedendo singole allocazioni più grandi
di 4M.
