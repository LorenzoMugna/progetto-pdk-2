[<- indice](./index.md)

## 1.2. Speedtest

<img src=./img/speedtest.png/>
    
Risultato del test: andamento delle allocazioni attive nel tempo per i tag
più rilevanti, cioè quelli che differivano maggiormente dalla baseline.

Un primo test è consistito nel registrare le allocazioni da parte del codice
kernel mentre veniva eseguito uno [speedtest](https://speedtest.net) della
connessione internet.

Utilizzando la procedura in [1. Test su PC](./1-test-su-pc.md) è stato
possibile ridurre il numero di tag rilevanti da 6900 (6902 - 2 linee iniziali di allocinfo) a 26 (immagine).

```
$ sudo cat /proc/allocinfo | wc -l
6902
```

Considerando che lo speedtest effettua separatmente un test per il download e
uno per l'upload, si nota immediatamente quando una fase finisce e inizia
l'altra.

Più nello specifico, si vede come nella fase di download sia coinvolto il tag
`mm/page_frag_cache.c:59 func:__page_frag_cache_refill`, mentre nella fase di
upload risulta coinvolto il tag `net/core/sock.c:3203
func:skb_page_frag_refill`.

Confrontando `<size>` e `<calls>` di singole entry in questi tag:

```
$ gunzip speedtest.csv.gz -c | grep "__page_frag_cache_refill"
1796985870.636629596;0;0;mm/page_frag_cache.c:63;func:__page_frag_cache_refill
1796985870.636629596;32768;1;mm/page_frag_cache.c:59;func:__page_frag_cache_refill
...
1796985877.692859657;15007744;458;mm/page_frag_cache.c:59;func:__page_frag_cache_refill
1796985878.054546355;10256384;313;mm/page_frag_cache.c:59;func:__page_frag_cache_refill
1796985878.413987845;3506176;107;mm/page_frag_cache.c:59;func:__page_frag_cache_refill
1796985878.787813715;12025856;367;mm/page_frag_cache.c:59;func:__page_frag_cache_refill
1796985879.159808537;0;0;mm/page_frag_cache.c:63;func:__page_frag_cache_refill
1796985879.159808537;32768;1;mm/page_frag_cache.c:59;func:__page_frag_cache_refill
...
```

Si nota che:

- 15007744/458 = 32768
- 10256384/313 = 32768
- 3506176/107 = 32768
- 12025856/367 = 32768
- 32768/1 = 32768
- ...

In generale `<size>/<calls>` = 32768 = 8 pagine => allocazioni esclusivamente di ordine 3.

Per la controparte in upload:

```
$ gunzip speedtest.csv.gz -c | grep "skb_page_frag_refill"
1796985870.636629596;0;0;net/core/sock.c:3212;func:skb_page_frag_refill
...
1796985892.715381205;0;0;net/core/sock.c:3212;func:skb_page_frag_refill
1796985892.715381205;39583744;1208;net/core/sock.c:3203;func:skb_page_frag_refill
1796985893.083406309;0;0;net/core/sock.c:3212;func:skb_page_frag_refill
1796985893.083406309;41451520;1265;net/core/sock.c:3203;func:skb_page_frag_refill
1796985893.831883477;38830080;1185;net/core/sock.c:3203;func:skb_page_frag_refill
1796985894.198701509;0;0;net/core/sock.c:3212;func:skb_page_frag_refill
1796985894.198701509;41779200;1275;net/core/sock.c:3203;func:skb_page_frag_refill
1796985894.558920704;0;0;net/core/sock.c:3212;func:skb_page_frag_refill
1796985894.558920704;39747584;1213;net/core/sock.c:3203;func:skb_page_frag_refill
1796985894.923584012;0;0;net/core/sock.c:3212;func:skb_page_frag_refill
1796985894.923584012;40042496;1222;net/core/sock.c:3203;func:skb_page_frag_refill
...
```

Svolgendo calcoli analoghi al punto precedente si nota che sono sempre allocazioni di ordine 3 (32768 byte per call).

### Call stack download (RX)

Le linee di codice rilevanti nel download sono:
`net/core/skbuff.c`

```c
/**
 *	__netdev_alloc_skb - allocate an skbuff for rx on a specific device
 *	@dev: network device to receive on
 *	@len: length to allocate
 *	@gfp_mask: get_free_pages mask, passed to alloc_skb
 *
 *	Allocate a new &sk_buff and assign it a usage count of one. The
 *	buffer has NET_SKB_PAD headroom built in. Users should allocate
 *	the headroom they think they need without accounting for the
 *	built in space. The built in space is used for optimisations.
 *
 *	%NULL is returned if there is no free memory.
 */
struct sk_buff *__netdev_alloc_skb(struct net_device *dev, unsigned int len,
				   gfp_t gfp_mask)
{
...

        data = page_frag_alloc(nc, len, gfp_mask);
```

`include/linux/page_frag_cache.h`:

```c
static inline void *page_frag_alloc(struct page_frag_cache *nc,
				    unsigned int fragsz, gfp_t gfp_mask)
{
	return __page_frag_alloc_align(nc, fragsz, gfp_mask, ~0u);
}
```

`mm/page_frag_cache.c`:

```c
void *__page_frag_alloc_align(struct page_frag_cache *nc,
			      unsigned int fragsz, gfp_t gfp_mask,
			      unsigned int align_mask)
{
	unsigned long encoded_page = nc->encoded_page;
	unsigned int size, offset;
	struct page *page;

	if (unlikely(!encoded_page)) {
refill:
		page = __page_frag_cache_refill(nc, gfp_mask);
...
```

Infine l'allocazione avviene in:

```c
static struct page *__page_frag_cache_refill(struct page_frag_cache *nc,
					     gfp_t gfp_mask)
{
	unsigned long order = PAGE_FRAG_CACHE_MAX_ORDER;
	struct page *page = NULL;
	gfp_t gfp = gfp_mask;

#if (PAGE_SIZE < PAGE_FRAG_CACHE_MAX_SIZE)
	gfp_mask = (gfp_mask & ~__GFP_DIRECT_RECLAIM) |  __GFP_COMP |
		   __GFP_NOWARN | __GFP_NORETRY | __GFP_NOMEMALLOC;
	page = __alloc_pages(gfp_mask, PAGE_FRAG_CACHE_MAX_ORDER,
			     numa_mem_id(), NULL);
#endif
	if (unlikely(!page)) {
		page = __alloc_pages(gfp, 0, numa_mem_id(), NULL);
		order = 0;
	}
...
```

### Call stack upload (TX)

`net/core/sock.c`

```c
/**
 * skb_page_frag_refill - check that a page_frag contains enough room
 * @sz: minimum size of the fragment we want to get
 * @pfrag: pointer to page_frag
 * @gfp: priority for memory allocation
 *
 * Note: While this allocator tries to use high order pages, there is
 * no guarantee that allocations succeed. Therefore, @sz MUST be
 * less or equal than PAGE_SIZE.
 */
bool skb_page_frag_refill(unsigned int sz, struct page_frag *pfrag, gfp_t gfp)
{
...
		pfrag->page = alloc_pages((gfp & ~__GFP_DIRECT_RECLAIM) |
					  __GFP_COMP | __GFP_NOWARN |
					  __GFP_NORETRY,
					  SKB_FRAG_PAGE_ORDER);
...
```
