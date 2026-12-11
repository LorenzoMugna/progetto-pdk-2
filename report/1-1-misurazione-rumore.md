[<- indice](./index.md)

## 1.1. misurazione rumore (sistema in idle)

**File relativo:** `baseline.csv.gz`

Per ottenere una baseline sullo stato delle allocazioni del kernel, è stata
effettuata una misurazione di tutti i dati presenti in `/proc/allocinfo` mentre
non viene fatto nulla sul sistema. Questo consente di filtrare velocemente i tag
che sono più utilizzati in un dato workload.
