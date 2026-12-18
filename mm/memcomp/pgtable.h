/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MM_MEMCOMP_PGTABLE_H
#define _MM_MEMCOMP_PGTABLE_H

#include <linux/mm.h>
#include <linux/swapops.h>

/*
 * Callers hold mmap_lock, a VMA read lock (MOVE), or the anon_vma
 * read lock (rmap). On this 6.1 tree those exclude teardown of an existing
 * anonymous PTE table. In particular, collapse takes anon_vma for write.
 * Derive both the PTE and its lock from the same PMD snapshot.
 */
static inline pte_t *memcomp_pte_offset_map_lock(struct mm_struct *mm,
		pmd_t *pmd, unsigned long addr, spinlock_t **ptlp)
{
	for (;;) {
		pmd_t snapshot = READ_ONCE(*pmd);
		spinlock_t *ptl;
		pte_t *pte;

		if (!pmd_present(snapshot) || pmd_trans_huge(snapshot) ||
		    pmd_devmap(snapshot) || unlikely(pmd_bad(snapshot)))
			return NULL;
		pte = pte_offset_map(&snapshot, addr);
		ptl = pte_lockptr(mm, &snapshot);
		spin_lock(ptl);
		if (pmd_same(snapshot, READ_ONCE(*pmd))) {
			*ptlp = ptl;
			return pte;
		}
		pte_unmap_unlock(pte, ptl);
	}
}

#endif
