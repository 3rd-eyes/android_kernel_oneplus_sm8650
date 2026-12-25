/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MM_MEMCOMP_COMPAT_6_1_H
#define _MM_MEMCOMP_COMPAT_6_1_H

#include <linux/mm.h>
#include <linux/swap.h>
#include <linux/swapops.h>
#include <linux/memcontrol.h>
#include <linux/mempolicy.h>
#include <linux/shrinker.h>
#include <linux/rmap.h>
#include <linux/mmu_notifier.h>
#include <linux/xxhash.h>
#include <linux/crypto.h>
#include <asm/cacheflush.h>

static inline swp_entry_t mc_folio_swap(const struct folio *folio)
{
	return (swp_entry_t){ .val = (unsigned long)folio->private };
}
static inline void mc_folio_set_swap(struct folio *folio, swp_entry_t entry)
{
	folio->private = (void *)entry.val;
}
static inline void mc_folio_clear_swap(struct folio *folio)
{
	folio->private = NULL;
}

#ifndef PMD_ORDER
#define PMD_ORDER HPAGE_PMD_ORDER
#endif
#ifndef TVA_IN_PF
#define TVA_IN_PF 0
#define TVA_ENFORCE_SYSFS 0
#endif
#ifndef NO_INTERLEAVE_INDEX
#define NO_INTERLEAVE_INDEX (-1)
#endif

static inline unsigned long thp_vma_allowable_orders(struct vm_area_struct *vma,
	unsigned long vm_flags, unsigned long tva_flags, unsigned long orders) { return 0; }
static inline unsigned long thp_vma_suitable_orders(struct vm_area_struct *vma,
	unsigned long addr, unsigned long orders) { return 0; }
static inline bool gfp_has_io_fs(gfp_t gfp) { return (gfp & (__GFP_IO | __GFP_FS)) == (__GFP_IO | __GFP_FS); }
#include "pgtable.h"

static inline bool pte_needs_soft_dirty_wp(struct vm_area_struct *vma, pte_t pte) { return false; }
static inline pte_t pte_move_swp_offset(pte_t pte, long delta)
{
	swp_entry_t entry = pte_to_swp_entry(pte);
	pte_t moved = swp_entry_to_pte(swp_entry(swp_type(entry),
						  swp_offset(entry) + delta));

	if (pte_swp_exclusive(pte))
		moved = pte_swp_mkexclusive(moved);
	if (pte_swp_soft_dirty(pte))
		moved = pte_swp_mksoft_dirty(moved);
	if (pte_swp_uffd_wp(pte))
		moved = pte_swp_mkuffd_wp(moved);
	return moved;
}
static inline void flush_icache_pages(struct vm_area_struct *vma, struct page *page, unsigned int nr)
{
	for (unsigned int i = 0; i < nr; i++) flush_icache_page(vma, page + i);
}
static inline void folio_add_new_anon_rmap(struct folio *folio, struct vm_area_struct *vma,
	unsigned long addr, int flags) { page_add_new_anon_rmap(&folio->page, vma, addr); }
static inline void folio_add_anon_rmap_pte(struct folio *folio, struct page *page,
	struct vm_area_struct *vma, unsigned long addr, int flags) { page_add_anon_rmap(page, vma, addr, flags); }
static inline void arch_do_swap_page_nr(struct mm_struct *mm, struct vm_area_struct *vma,
	unsigned long addr, pte_t pte, pte_t oldpte, int nr) { arch_do_swap_page(mm, vma, addr, pte, oldpte); }
static inline void update_mmu_cache_range(struct vm_fault *vmf, struct vm_area_struct *vma,
	unsigned long addr, pte_t *ptep, unsigned int nr) { update_mmu_cache(vma, addr, ptep); }
static inline void set_ptes(struct mm_struct *mm, unsigned long addr, pte_t *ptep, pte_t pte, unsigned int nr)
{
	for (unsigned int i = 0; i < nr; i++) {
		set_pte_at(mm, addr + i * PAGE_SIZE, ptep + i, pte);
		pte = pfn_pte(pte_pfn(pte) + 1, pte_pgprot(pte));
	}
}
static inline struct obj_cgroup *get_obj_cgroup_from_folio(struct folio *folio) { return get_obj_cgroup_from_page(&folio->page); }
static inline struct folio *vma_alloc_zeroed_movable_folio(struct vm_area_struct *vma, unsigned long vaddr)
{
	struct page *page = alloc_zeroed_user_highpage_movable(vma, vaddr);
	return page ? page_folio(page) : NULL;
}
static inline vm_fault_t vmf_anon_prepare(struct vm_fault *vmf) { return anon_vma_prepare(vmf->vma) ? VM_FAULT_OOM : 0; }
static inline pgoff_t swap_cache_index(swp_entry_t entry) { return swp_offset(entry); }
static inline void deferred_split_folio(struct folio *folio, bool partially_mapped) {}
static inline void deferred_split_folio_remapped(struct folio *folio) {}
static inline int mem_cgroup_memcomp_charge(struct folio *folio, struct mm_struct *mm, gfp_t gfp, u16 owner_id) { return mem_cgroup_charge(folio, mm, gfp); }
static inline int mem_cgroup_memcomp_id_get_checked(struct folio *folio, u16 *id) { *id = 0; return 0; }
static inline bool mem_cgroup_memcomp_id_get_ref(u16 id) { return true; }
static inline void mem_cgroup_memcomp_id_put(u16 id) {}
extern void swap_readpage(struct page *page, bool synchronous, struct swap_iocb **plug);
static inline void *workingset_memcomp_eviction(struct folio *folio, struct mem_cgroup *target_memcg)
{
	return workingset_eviction(folio, target_memcg);
}
static inline void swap_memcomp_transport_set(struct swap_info_struct *si, bool enabled) {}
static inline void swap_read_folio_memcomp(struct folio *folio, void *plug)
{
	swap_readpage(&folio->page, false, (struct swap_iocb **)plug);
}
static inline struct shrinker *shrinker_alloc(unsigned int flags, const char *fmt, ...)
{
	struct shrinker *s = kzalloc(sizeof(struct shrinker), GFP_KERNEL);
	if (s) {
		s->flags = flags;
		s->seeks = DEFAULT_SEEKS;
	}
	return s;
}
static inline void shrinker_register(struct shrinker *shrinker)
{
	if (shrinker)
		register_shrinker(shrinker, "memcomp");
}
static inline void shrinker_free(struct shrinker *shrinker)
{
	if (!shrinker)
		return;
	if (shrinker->flags & SHRINKER_REGISTERED) {
		unregister_shrinker(shrinker);
		shrinker->flags &= ~SHRINKER_REGISTERED;
	}
	kfree(shrinker);
}

#endif /* _MM_MEMCOMP_COMPAT_6_1_H */
