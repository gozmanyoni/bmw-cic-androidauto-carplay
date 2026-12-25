; Made by sched.cpp from kernels.la. Do not edit: change kernels.la and run ./make.sh here.

; k_rp_0: 34 instructions, 6 cycles per iteration (the units allow 5), 4 iterations overlap
;   k: one rc pa pb pc qa qb
	.global	k_rp_0
	.section .text.k_rp_0,"ax",@progbits
	.align	5
k_rp_0:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-8, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	4, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	ldw	.d1t1	*+a0[0], a19
	ldw	.d1t1	*+a0[1], a27
||	ldw	.d2t2	*+b1[0], b27
	ldw	.d1t1	*+a0[3], a25
||	ldw	.d2t2	*+b1[1], b25
	ldw	.d1t1	*+a0[4], a23
||	ldw	.d2t2	*+b1[2], b23
	ldw	.d1t1	*+a0[6], a21
||	ldw	.d2t2	*+b1[5], b21
||	[b0]	b	.s2	.Lflat_k_rp_0
	nop	4
	add	.l2	-5, b2, b19
	nop	2
	ldndw	.d1t2	*a23++[1], b17:b16
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
	ldndw	.d1t1	*a25++[1], a5:a4
	ldndw	.d2t2	*b23++[1], b9:b8
	nop	2
	mpyu4	.m1x	a19, b16, a7:a6
||	mpyu4	.m2	b17, b27, b5:b4
	ldndw	.d1t2	*a23++[1], b17:b16
	ldndw	.d1t1	*a25++[1], a5:a4
||	mpyu4	.m2	b9, b27, b9:b8
||	mpyu4	.m1	a4, a19, a9:a8
	ldndw	.d2t2	*b23++[1], b9:b8
	mpyu4	.m1x	a19, b8, a7:a6
||	mpyu4	.m2x	b27, a5, b7:b6
	rotl	.m1	a6, a27, a29
||	rotl	.m2	b4, b25, b17
	mpyu4	.m1x	a19, b16, a7:a6
||	mpyu4	.m2	b17, b27, b5:b4
||	shl	.s2	b9, 8, b29
||	shl	.s1	a9, 8, a9
	ldndw	.d1t2	*a23++[1], b17:b16
||	rotl	.m1	a7, a27, a7
||	rotl	.m2	b5, b25, b9
||	shl	.s2	b8, 8, b5
||	shl	.s1	a8, 8, a17
	ldndw	.d1t1	*a25++[1], a5:a4
||	shl	.s1	a7, 8, a17
||	mpyu4	.m2	b9, b27, b9:b8
||	or	.l2	b17, b5, b16
||	mpyu4	.m1	a4, a19, a9:a8
||	or	.l1	a29, a17, a8
||	shl	.s2	b6, 8, b5
	ldndw	.d2t2	*b23++[1], b9:b8
||	shl	.s1	a6, 8, a31
||	or	.d1	a7, a17, a17
||	or	.l2	b9, b29, b17
||	or	.l1	a7, a9, a9
||	or	.s2	b17, b5, b6
	mpyu4	.m1x	a19, b8, a7:a6
||	or	.l1	a29, a31, a16
||	stdw	.d2t2	b17:b16, *+b21[1]
||	mpyu4	.m2x	b27, a5, b7:b6
||	shl	.s2	b7, 8, b17
||	stdw	.d1t1	a9:a8, *a21++[2]
.Lloop_k_rp_0:
	rotl	.m1	a6, a27, a29
||	rotl	.m2	b4, b25, b17
||	stdw	.d2t1	a17:a16, *b21++[2]
||	or	.l2	b9, b17, b7
||	bdec	.s2	.Lloop_k_rp_0, b19
	mpyu4	.m1x	a19, b16, a7:a6
||	mpyu4	.m2	b17, b27, b5:b4
||	shl	.s2	b9, 8, b29
||	shl	.s1	a9, 8, a9
||	stdw	.d1t2	b7:b6, *-a21[1]
	ldndw	.d1t2	*a23++[1], b17:b16
||	rotl	.m1	a7, a27, a7
||	rotl	.m2	b5, b25, b9
||	shl	.s2	b8, 8, b5
||	shl	.s1	a8, 8, a17
	ldndw	.d1t1	*a25++[1], a5:a4
||	shl	.s1	a7, 8, a17
||	mpyu4	.m2	b9, b27, b9:b8
||	or	.l2	b17, b5, b16
||	mpyu4	.m1	a4, a19, a9:a8
||	or	.l1	a29, a17, a8
||	shl	.s2	b6, 8, b5
	ldndw	.d2t2	*b23++[1], b9:b8
||	shl	.s1	a6, 8, a31
||	or	.d1	a7, a17, a17
||	or	.l2	b9, b29, b17
||	or	.l1	a7, a9, a9
||	or	.s2	b17, b5, b6
	mpyu4	.m1x	a19, b8, a7:a6
||	or	.l1	a29, a31, a16
||	stdw	.d2t2	b17:b16, *+b21[1]
||	mpyu4	.m2x	b27, a5, b7:b6
||	shl	.s2	b7, 8, b17
||	stdw	.d1t1	a9:a8, *a21++[2]
; epilog
	rotl	.m1	a6, a27, a29
||	rotl	.m2	b4, b25, b17
||	stdw	.d2t1	a17:a16, *b21++[2]
||	or	.l2	b9, b17, b7
	mpyu4	.m1x	a19, b16, a7:a6
||	mpyu4	.m2	b17, b27, b5:b4
||	shl	.s2	b9, 8, b29
||	shl	.s1	a9, 8, a9
||	stdw	.d1t2	b7:b6, *-a21[1]
	rotl	.m1	a7, a27, a7
||	rotl	.m2	b5, b25, b9
||	shl	.s2	b8, 8, b5
||	shl	.s1	a8, 8, a17
	shl	.s1	a7, 8, a17
||	mpyu4	.m2	b9, b27, b9:b8
||	or	.l2	b17, b5, b16
||	mpyu4	.m1	a4, a19, a9:a8
||	or	.l1	a29, a17, a8
||	shl	.s2	b6, 8, b5
	shl	.s1	a6, 8, a31
||	or	.d1	a7, a17, a17
||	or	.l2	b9, b29, b17
||	or	.l1	a7, a9, a9
||	or	.s2	b17, b5, b6
	mpyu4	.m1x	a19, b8, a7:a6
||	or	.l1	a29, a31, a16
||	stdw	.d2t2	b17:b16, *+b21[1]
||	mpyu4	.m2x	b27, a5, b7:b6
||	shl	.s2	b7, 8, b17
||	stdw	.d1t1	a9:a8, *a21++[2]
	rotl	.m1	a6, a27, a29
||	rotl	.m2	b4, b25, b17
||	stdw	.d2t1	a17:a16, *b21++[2]
||	or	.l2	b9, b17, b7
	shl	.s2	b9, 8, b29
||	shl	.s1	a9, 8, a9
||	stdw	.d1t2	b7:b6, *-a21[1]
	rotl	.m1	a7, a27, a7
||	rotl	.m2	b5, b25, b9
||	shl	.s2	b8, 8, b5
||	shl	.s1	a8, 8, a17
	shl	.s1	a7, 8, a17
||	or	.l2	b17, b5, b16
||	or	.l1	a29, a17, a8
||	shl	.s2	b6, 8, b5
	shl	.s1	a6, 8, a31
||	or	.d1	a7, a17, a17
||	or	.l2	b9, b29, b17
||	or	.l1	a7, a9, a9
||	or	.s2	b17, b5, b6
	or	.l1	a29, a31, a16
||	stdw	.d2t2	b17:b16, *+b21[1]
||	shl	.s2	b7, 8, b17
||	stdw	.d1t1	a9:a8, *a21++[2]
	stdw	.d2t1	a17:a16, *b21++[2]
||	or	.l2	b9, b17, b7
	stdw	.d1t2	b7:b6, *-a21[1]
.Ldone_k_rp_0:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	8, b15
	nop	1
.Lflat_k_rp_0:		; n < 4
	add	.l2	-2, b2, b19
.Lfl_k_rp_0:
	nop	2
	ldndw	.d1t2	*a23++[1], b17:b16
	ldndw	.d1t1	*a25++[1], a5:a4
	ldndw	.d2t2	*b23++[1], b9:b8
	nop	2
	mpyu4	.m1x	a19, b16, a7:a6
||	mpyu4	.m2	b17, b27, b5:b4
	nop	1
	mpyu4	.m2	b9, b27, b9:b8
||	mpyu4	.m1	a4, a19, a9:a8
	nop	1
	mpyu4	.m1x	a19, b8, a7:a6
||	mpyu4	.m2x	b27, a5, b7:b6
	rotl	.m1	a6, a27, a29
||	rotl	.m2	b4, b25, b17
	shl	.s2	b9, 8, b29
||	shl	.s1	a9, 8, a9
	rotl	.m1	a7, a27, a7
||	rotl	.m2	b5, b25, b9
||	shl	.s2	b8, 8, b5
||	shl	.s1	a8, 8, a17
	shl	.s1	a7, 8, a17
||	or	.l2	b17, b5, b16
||	or	.l1	a29, a17, a8
||	shl	.s2	b6, 8, b5
	shl	.s1	a6, 8, a31
||	or	.d1	a7, a17, a17
||	or	.l2	b9, b29, b17
||	or	.l1	a7, a9, a9
||	or	.s2	b17, b5, b6
	or	.l1	a29, a31, a16
||	stdw	.d2t2	b17:b16, *+b21[1]
||	shl	.s2	b7, 8, b17
||	stdw	.d1t1	a9:a8, *a21++[2]
	stdw	.d2t1	a17:a16, *b21++[2]
||	or	.l2	b9, b17, b7
||	bdec	.s2	.Lfl_k_rp_0, b19
	stdw	.d1t2	b7:b6, *-a21[1]
	nop	4
	b	.s2	.Ldone_k_rp_0
	nop	5

; k_rp_1: 30 instructions, 6 cycles per iteration (the units allow 5), 4 iterations overlap
;   k: one rc pa pb pc qa qb
	.global	k_rp_1
	.section .text.k_rp_1,"ax",@progbits
	.align	5
k_rp_1:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-8, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	4, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	ldw	.d1t1	*+a0[0], a21
	ldw	.d1t1	*+a0[1], a29
||	ldw	.d2t2	*+b1[0], b29
	ldw	.d1t1	*+a0[2], a27
||	ldw	.d2t2	*+b1[1], b27
	ldw	.d1t1	*+a0[3], a25
||	ldw	.d2t2	*+b1[4], b25
	ldw	.d1t1	*+a0[5], a23
||	ldw	.d2t2	*+b1[6], b23
||	[b0]	b	.s2	.Lflat_k_rp_1
	nop	4
	add	.l2	-5, b2, b21
	nop	2
	ldndw	.d2t2	*b25++[1], b19:b18
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
	nop	3
	ldndw	.d1t1	*a25++[1], a9:a8
	ldndw	.d1t2	*a27++[1], b17:b16
||	mpyu4	.m1x	a21, b18, a17:a16
	ldndw	.d2t2	*b25++[1], b19:b18
||	mpyu4	.m2	b19, b29, b9:b8
	nop	2
	mpyu4	.m1	a8, a21, a7:a6
	ldndw	.d1t1	*a25++[1], a9:a8
||	rotl	.m1	a17, a29, a7
||	mpyu4	.m2	b17, b29, b7:b6
	ldndw	.d1t2	*a27++[1], b17:b16
||	mpyu4	.m1x	a21, b18, a17:a16
||	rotl	.m2	b9, b27, b31
	ldndw	.d2t2	*b25++[1], b19:b18
||	mpyu4	.m2	b19, b29, b9:b8
||	rotl	.m1	a16, a29, a19
||	shl	.s1	a7, 8, a31
	rotl	.m2	b8, b27, b5
||	mpyu4	.m1x	a21, b16, a7:a6
||	shl	.s2	b31, 8, b31
	shl	.s1	a19, 8, a19
||	mpyu4	.m2x	b29, a9, b7:b6
	shl	.s2	b5, 8, b1
||	mpyu4	.m1	a8, a21, a7:a6
.Lloop_k_rp_1:
	ldndw	.d1t1	*a25++[1], a9:a8
||	rotl	.m1	a17, a29, a7
||	mpyu4	.m2	b17, b29, b7:b6
||	or	.l2	b6, b1, b4
||	or	.s1	a6, a19, a4
||	or	.l1	a7, a31, a5
||	bdec	.s2	.Lloop_k_rp_1, b21
	ldndw	.d1t2	*a27++[1], b17:b16
||	mpyu4	.m1x	a21, b18, a17:a16
||	rotl	.m2	b9, b27, b31
||	or	.s1	a6, a19, a18
||	or	.l1	a7, a31, a19
||	or	.l2	b7, b31, b5
	ldndw	.d2t2	*b25++[1], b19:b18
||	mpyu4	.m2	b19, b29, b9:b8
||	rotl	.m1	a16, a29, a19
||	shl	.s1	a7, 8, a31
||	or	.l2	b6, b1, b6
||	or	.s2	b7, b31, b7
	rotl	.m2	b8, b27, b5
||	mpyu4	.m1x	a21, b16, a7:a6
||	shl	.s2	b31, 8, b31
||	stdw	.d1t1	a19:a18, *a23++[2]
||	stdw	.d2t2	b7:b6, *+b23[1]
	shl	.s1	a19, 8, a19
||	stdw	.d1t2	b5:b4, *-a23[1]
||	mpyu4	.m2x	b29, a9, b7:b6
||	stdw	.d2t1	a5:a4, *b23++[2]
	shl	.s2	b5, 8, b1
||	mpyu4	.m1	a8, a21, a7:a6
; epilog
	ldndw	.d1t1	*a25++[1], a9:a8
||	rotl	.m1	a17, a29, a7
||	mpyu4	.m2	b17, b29, b7:b6
||	or	.l2	b6, b1, b4
||	or	.s1	a6, a19, a4
||	or	.l1	a7, a31, a5
	ldndw	.d1t2	*a27++[1], b17:b16
||	mpyu4	.m1x	a21, b18, a17:a16
||	rotl	.m2	b9, b27, b31
||	or	.s1	a6, a19, a18
||	or	.l1	a7, a31, a19
||	or	.l2	b7, b31, b5
	mpyu4	.m2	b19, b29, b9:b8
||	rotl	.m1	a16, a29, a19
||	shl	.s1	a7, 8, a31
||	or	.l2	b6, b1, b6
||	or	.s2	b7, b31, b7
	rotl	.m2	b8, b27, b5
||	mpyu4	.m1x	a21, b16, a7:a6
||	shl	.s2	b31, 8, b31
||	stdw	.d1t1	a19:a18, *a23++[2]
||	stdw	.d2t2	b7:b6, *+b23[1]
	shl	.s1	a19, 8, a19
||	stdw	.d1t2	b5:b4, *-a23[1]
||	mpyu4	.m2x	b29, a9, b7:b6
||	stdw	.d2t1	a5:a4, *b23++[2]
	shl	.s2	b5, 8, b1
||	mpyu4	.m1	a8, a21, a7:a6
	rotl	.m1	a17, a29, a7
||	mpyu4	.m2	b17, b29, b7:b6
||	or	.l2	b6, b1, b4
||	or	.s1	a6, a19, a4
||	or	.l1	a7, a31, a5
	rotl	.m2	b9, b27, b31
||	or	.s1	a6, a19, a18
||	or	.l1	a7, a31, a19
||	or	.l2	b7, b31, b5
	rotl	.m1	a16, a29, a19
||	shl	.s1	a7, 8, a31
||	or	.l2	b6, b1, b6
||	or	.s2	b7, b31, b7
	rotl	.m2	b8, b27, b5
||	mpyu4	.m1x	a21, b16, a7:a6
||	shl	.s2	b31, 8, b31
||	stdw	.d1t1	a19:a18, *a23++[2]
||	stdw	.d2t2	b7:b6, *+b23[1]
	shl	.s1	a19, 8, a19
||	stdw	.d1t2	b5:b4, *-a23[1]
||	mpyu4	.m2x	b29, a9, b7:b6
||	stdw	.d2t1	a5:a4, *b23++[2]
	shl	.s2	b5, 8, b1
	or	.l2	b6, b1, b4
||	or	.s1	a6, a19, a4
||	or	.l1	a7, a31, a5
	or	.s1	a6, a19, a18
||	or	.l1	a7, a31, a19
||	or	.l2	b7, b31, b5
	or	.l2	b6, b1, b6
||	or	.s2	b7, b31, b7
	stdw	.d1t1	a19:a18, *a23++[2]
||	stdw	.d2t2	b7:b6, *+b23[1]
	stdw	.d1t2	b5:b4, *-a23[1]
||	stdw	.d2t1	a5:a4, *b23++[2]
.Ldone_k_rp_1:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	8, b15
	nop	1
.Lflat_k_rp_1:		; n < 4
	add	.l2	-2, b2, b21
.Lfl_k_rp_1:
	nop	2
	ldndw	.d2t2	*b25++[1], b19:b18
	nop	3
	ldndw	.d1t1	*a25++[1], a9:a8
	ldndw	.d1t2	*a27++[1], b17:b16
||	mpyu4	.m1x	a21, b18, a17:a16
	mpyu4	.m2	b19, b29, b9:b8
	nop	2
	mpyu4	.m1	a8, a21, a7:a6
	rotl	.m1	a17, a29, a7
||	mpyu4	.m2	b17, b29, b7:b6
	rotl	.m2	b9, b27, b31
	rotl	.m1	a16, a29, a19
||	shl	.s1	a7, 8, a31
	rotl	.m2	b8, b27, b5
||	mpyu4	.m1x	a21, b16, a7:a6
||	shl	.s2	b31, 8, b31
	shl	.s1	a19, 8, a19
||	mpyu4	.m2x	b29, a9, b7:b6
	shl	.s2	b5, 8, b1
	or	.l2	b6, b1, b4
||	or	.s1	a6, a19, a4
||	or	.l1	a7, a31, a5
||	bdec	.s2	.Lfl_k_rp_1, b21
	or	.s1	a6, a19, a18
||	or	.l1	a7, a31, a19
||	or	.l2	b7, b31, b5
	or	.l2	b6, b1, b6
||	or	.s2	b7, b31, b7
	stdw	.d1t1	a19:a18, *a23++[2]
||	stdw	.d2t2	b7:b6, *+b23[1]
	stdw	.d1t2	b5:b4, *-a23[1]
||	stdw	.d2t1	a5:a4, *b23++[2]
	nop	1
	b	.s2	.Ldone_k_rp_1
	nop	5

; k_rp_2: 38 instructions, 6 cycles per iteration (the units allow 5), 4 iterations overlap
;   k: one rc pa pb pc qa qb
	.global	k_rp_2
	.section .text.k_rp_2,"ax",@progbits
	.align	5
k_rp_2:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-8, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	4, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	ldw	.d1t1	*+a0[0], a19
	ldw	.d1t1	*+a0[1], a23
||	ldw	.d2t2	*+b1[0], b19
	ldw	.d1t1	*+a0[2], a25
||	ldw	.d2t2	*+b1[1], b21
	ldw	.d1t1	*+a0[4], a21
||	ldw	.d2t2	*+b1[3], b25
	ldw	.d1t1	*+a0[5], a27
||	ldw	.d2t2	*+b1[6], b23
||	[b0]	b	.s2	.Lflat_k_rp_2
	nop	4
	add	.l1x	-5, b2, a29
	nop	2
	ldndw	.d2t1	*b25++[1], a5:a4
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
	nop	2
	ldndw	.d1t2	*a21++[1], b17:b16
	ldndw	.d1t2	*a25++[1], b7:b6
	nop	1
	ldndw	.d2t1	*b25++[1], a5:a4
	swap4	.l1	a5, a31
	mpyu4	.m1x	a19, b16, a7:a6
||	mpyu4	.m2	b17, b19, b5:b4
||	swap4	.l1	a4, a5
	ldndw	.d1t2	*a21++[1], b17:b16
||	swap4	.l2	b7, b27
	ldndw	.d1t2	*a25++[1], b7:b6
||	swap4	.l2	b6, b27
||	mpyu4	.m2	b27, b19, b9:b8
||	mpyu4	.m1	a5, a19, a9:a8
	nop	1
	ldndw	.d2t1	*b25++[1], a5:a4
||	mpyu4	.m1x	a19, b27, a17:a16
||	mpyu4	.m2x	b19, a31, b5:b4
	rotl	.m1	a7, a23, a3
||	rotl	.m2	b5, b21, b17
||	swap4	.l1	a5, a31
	mpyu4	.m1x	a19, b16, a7:a6
||	mpyu4	.m2	b17, b19, b5:b4
||	shl	.s2	b9, 8, b9
||	swap4	.l1	a4, a5
||	shl	.s1	a8, 8, a7
	ldndw	.d1t2	*a21++[1], b17:b16
||	rotl	.m1	a6, a23, a1
||	rotl	.m2	b4, b21, b4
||	swap4	.l2	b7, b27
||	shl	.s2	b8, 8, b7
||	shl	.s1	a9, 8, a9
.Lloop_k_rp_2:
	ldndw	.d1t2	*a25++[1], b7:b6
||	swap4	.l2	b6, b27
||	mpyu4	.m2	b27, b19, b9:b8
||	or	.d2	b17, b9, b9
||	mpyu4	.m1	a5, a19, a9:a8
||	or	.l1	a3, a9, a9
||	shl	.s2	b4, 8, b6
||	bdec	.s1	.Lloop_k_rp_2, a29
	shl	.s1	a16, 8, a16
||	or	.d2	b4, b7, b8
||	or	.l1	a1, a7, a8
||	or	.l2	b4, b6, b6
||	shl	.s2	b5, 8, b7
	ldndw	.d2t1	*b25++[1], a5:a4
||	mpyu4	.m1x	a19, b27, a17:a16
||	or	.l1	a1, a16, a16
||	shl	.s1	a17, 8, a31
||	mpyu4	.m2x	b19, a31, b5:b4
||	or	.l2	b17, b7, b7
	rotl	.m1	a7, a23, a3
||	rotl	.m2	b5, b21, b17
||	or	.s1	a3, a31, a17
||	stdw	.d1t2	b9:b8, *+a27[1]
||	swap4	.l1	a5, a31
||	stdw	.d2t1	a9:a8, *b23++[2]
	mpyu4	.m1x	a19, b16, a7:a6
||	mpyu4	.m2	b17, b19, b5:b4
||	shl	.s2	b9, 8, b9
||	stdw	.d1t1	a17:a16, *a27++[2]
||	swap4	.l1	a4, a5
||	shl	.s1	a8, 8, a7
||	stdw	.d2t2	b7:b6, *-b23[1]
	ldndw	.d1t2	*a21++[1], b17:b16
||	rotl	.m1	a6, a23, a1
||	rotl	.m2	b4, b21, b4
||	swap4	.l2	b7, b27
||	shl	.s2	b8, 8, b7
||	shl	.s1	a9, 8, a9
; epilog
	ldndw	.d1t2	*a25++[1], b7:b6
||	swap4	.l2	b6, b27
||	mpyu4	.m2	b27, b19, b9:b8
||	or	.d2	b17, b9, b9
||	mpyu4	.m1	a5, a19, a9:a8
||	or	.l1	a3, a9, a9
||	shl	.s2	b4, 8, b6
	shl	.s1	a16, 8, a16
||	or	.d2	b4, b7, b8
||	or	.l1	a1, a7, a8
||	or	.l2	b4, b6, b6
||	shl	.s2	b5, 8, b7
	mpyu4	.m1x	a19, b27, a17:a16
||	or	.l1	a1, a16, a16
||	shl	.s1	a17, 8, a31
||	mpyu4	.m2x	b19, a31, b5:b4
||	or	.l2	b17, b7, b7
	rotl	.m1	a7, a23, a3
||	rotl	.m2	b5, b21, b17
||	or	.s1	a3, a31, a17
||	stdw	.d1t2	b9:b8, *+a27[1]
||	swap4	.l1	a5, a31
||	stdw	.d2t1	a9:a8, *b23++[2]
	mpyu4	.m1x	a19, b16, a7:a6
||	mpyu4	.m2	b17, b19, b5:b4
||	shl	.s2	b9, 8, b9
||	stdw	.d1t1	a17:a16, *a27++[2]
||	swap4	.l1	a4, a5
||	shl	.s1	a8, 8, a7
||	stdw	.d2t2	b7:b6, *-b23[1]
	rotl	.m1	a6, a23, a1
||	rotl	.m2	b4, b21, b4
||	swap4	.l2	b7, b27
||	shl	.s2	b8, 8, b7
||	shl	.s1	a9, 8, a9
	swap4	.l2	b6, b27
||	mpyu4	.m2	b27, b19, b9:b8
||	or	.d2	b17, b9, b9
||	mpyu4	.m1	a5, a19, a9:a8
||	or	.l1	a3, a9, a9
||	shl	.s2	b4, 8, b6
	shl	.s1	a16, 8, a16
||	or	.d2	b4, b7, b8
||	or	.l1	a1, a7, a8
||	or	.l2	b4, b6, b6
||	shl	.s2	b5, 8, b7
	mpyu4	.m1x	a19, b27, a17:a16
||	or	.l1	a1, a16, a16
||	shl	.s1	a17, 8, a31
||	mpyu4	.m2x	b19, a31, b5:b4
||	or	.l2	b17, b7, b7
	rotl	.m1	a7, a23, a3
||	rotl	.m2	b5, b21, b17
||	or	.s1	a3, a31, a17
||	stdw	.d1t2	b9:b8, *+a27[1]
||	stdw	.d2t1	a9:a8, *b23++[2]
	shl	.s2	b9, 8, b9
||	stdw	.d1t1	a17:a16, *a27++[2]
||	shl	.s1	a8, 8, a7
||	stdw	.d2t2	b7:b6, *-b23[1]
	rotl	.m1	a6, a23, a1
||	rotl	.m2	b4, b21, b4
||	shl	.s2	b8, 8, b7
||	shl	.s1	a9, 8, a9
	or	.d2	b17, b9, b9
||	or	.l1	a3, a9, a9
||	shl	.s2	b4, 8, b6
	shl	.s1	a16, 8, a16
||	or	.d2	b4, b7, b8
||	or	.l1	a1, a7, a8
||	or	.l2	b4, b6, b6
||	shl	.s2	b5, 8, b7
	or	.l1	a1, a16, a16
||	shl	.s1	a17, 8, a31
||	or	.l2	b17, b7, b7
	or	.s1	a3, a31, a17
||	stdw	.d1t2	b9:b8, *+a27[1]
||	stdw	.d2t1	a9:a8, *b23++[2]
	stdw	.d1t1	a17:a16, *a27++[2]
||	stdw	.d2t2	b7:b6, *-b23[1]
.Ldone_k_rp_2:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	8, b15
	nop	1
.Lflat_k_rp_2:		; n < 4
	add	.l1x	-2, b2, a29
.Lfl_k_rp_2:
	nop	2
	ldndw	.d2t1	*b25++[1], a5:a4
	nop	2
	ldndw	.d1t2	*a21++[1], b17:b16
	ldndw	.d1t2	*a25++[1], b7:b6
	nop	2
	swap4	.l1	a5, a31
	mpyu4	.m1x	a19, b16, a7:a6
||	mpyu4	.m2	b17, b19, b5:b4
||	swap4	.l1	a4, a5
	swap4	.l2	b7, b27
	swap4	.l2	b6, b27
||	mpyu4	.m2	b27, b19, b9:b8
||	mpyu4	.m1	a5, a19, a9:a8
	nop	1
	mpyu4	.m1x	a19, b27, a17:a16
||	mpyu4	.m2x	b19, a31, b5:b4
	rotl	.m1	a7, a23, a3
||	rotl	.m2	b5, b21, b17
	shl	.s2	b9, 8, b9
||	shl	.s1	a8, 8, a7
	rotl	.m1	a6, a23, a1
||	rotl	.m2	b4, b21, b4
||	shl	.s2	b8, 8, b7
||	shl	.s1	a9, 8, a9
	or	.d2	b17, b9, b9
||	or	.l1	a3, a9, a9
||	shl	.s2	b4, 8, b6
||	bdec	.s1	.Lfl_k_rp_2, a29
	shl	.s1	a16, 8, a16
||	or	.d2	b4, b7, b8
||	or	.l1	a1, a7, a8
||	or	.l2	b4, b6, b6
||	shl	.s2	b5, 8, b7
	or	.l1	a1, a16, a16
||	shl	.s1	a17, 8, a31
||	or	.l2	b17, b7, b7
	or	.s1	a3, a31, a17
||	stdw	.d1t2	b9:b8, *+a27[1]
||	stdw	.d2t1	a9:a8, *b23++[2]
	stdw	.d1t1	a17:a16, *a27++[2]
||	stdw	.d2t2	b7:b6, *-b23[1]
	nop	1
	b	.s2	.Ldone_k_rp_2
	nop	5

; k_rp_3: 34 instructions, 6 cycles per iteration (the units allow 5), 5 iterations overlap
;   k: one rc pa pb pc qa qb
	.global	k_rp_3
	.section .text.k_rp_3,"ax",@progbits
	.align	5
k_rp_3:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-8, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	5, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	ldw	.d2t2	*+b1[0], b27
	ldw	.d1t1	*+a0[0], a21
||	ldw	.d2t2	*+b1[1], b25
	ldw	.d1t1	*+a0[1], a27
||	ldw	.d2t2	*+b1[3], b23
	ldw	.d1t1	*+a0[2], a25
||	ldw	.d2t2	*+b1[4], b21
	ldw	.d1t1	*+a0[5], a23
||	ldw	.d2t2	*+b1[6], b19
||	[b0]	b	.s2	.Lflat_k_rp_3
	nop	4
	add	.l1x	-6, b2, a19
	nop	5
	ldndw	.d2t2	*b21++[1], b17:b16
||	nop
	nop	1
	ldndw	.d1t1	*a25++[1], a7:a6
	ldndw	.d2t2	*b23++[1], b7:b6
	nop	1
	mpyu4	.m1x	a21, b16, a9:a8
||	mpyu4	.m2	b17, b27, b5:b4
	ldndw	.d2t2	*b21++[1], b17:b16
	nop	1
	ldndw	.d1t1	*a25++[1], a7:a6
||	swap4	.l1	a6, a31
||	swap4	.l2	b7, b17
	ldndw	.d2t2	*b23++[1], b7:b6
||	mpyu4	.m1	a31, a21, a5:a4
||	mpyu4	.m2	b17, b27, b9:b8
	rotl	.m1	a8, a27, a5
||	rotl	.m2	b5, b25, b7
||	swap4	.l1	a7, a31
	mpyu4	.m1x	a21, b16, a9:a8
||	mpyu4	.m2	b17, b27, b5:b4
	ldndw	.d2t2	*b21++[1], b17:b16
||	rotl	.m1	a9, a27, a17
||	rotl	.m2	b4, b25, b17
||	shl	.s1	a5, 8, a29
||	swap4	.l1x	b6, a9
	mpyu4	.m2x	b27, a31, b9:b8
||	shl	.s2	b7, 8, b29
||	mpyu4	.m1	a9, a21, a5:a4
	ldndw	.d1t1	*a25++[1], a7:a6
||	swap4	.l1	a6, a31
||	shl	.s1	a17, 8, a17
||	shl	.s2	b17, 8, b7
||	swap4	.l2	b7, b17
||	or	.d2	b9, b29, b9
	ldndw	.d2t2	*b23++[1], b7:b6
||	mpyu4	.m1	a31, a21, a5:a4
||	or	.s1	a4, a29, a4
||	or	.l1	a5, a17, a5
||	mpyu4	.m2	b17, b27, b9:b8
||	or	.l2	b8, b7, b8
	rotl	.m1	a8, a27, a5
||	rotl	.m2	b5, b25, b7
||	swap4	.l1	a7, a31
||	stdw	.d1t1	a5:a4, *a23++[2]
||	stdw	.d2t2	b9:b8, *+b19[1]
	mpyu4	.m1x	a21, b16, a9:a8
||	mpyu4	.m2	b17, b27, b5:b4
||	or	.s2	b8, b7, b16
||	or	.l2	b9, b29, b17
||	or	.l1	a4, a29, a16
||	or	.s1	a5, a17, a17
	ldndw	.d2t2	*b21++[1], b17:b16
||	rotl	.m1	a9, a27, a17
||	rotl	.m2	b4, b25, b17
||	shl	.s1	a5, 8, a29
||	swap4	.l1x	b6, a9
.Lloop_k_rp_3:
	mpyu4	.m2x	b27, a31, b9:b8
||	shl	.s2	b7, 8, b29
||	stdw	.d1t2	b17:b16, *-a23[1]
||	mpyu4	.m1	a9, a21, a5:a4
||	stdw	.d2t1	a17:a16, *b19++[2]
||	bdec	.s1	.Lloop_k_rp_3, a19
	ldndw	.d1t1	*a25++[1], a7:a6
||	swap4	.l1	a6, a31
||	shl	.s1	a17, 8, a17
||	shl	.s2	b17, 8, b7
||	swap4	.l2	b7, b17
||	or	.d2	b9, b29, b9
	ldndw	.d2t2	*b23++[1], b7:b6
||	mpyu4	.m1	a31, a21, a5:a4
||	or	.s1	a4, a29, a4
||	or	.l1	a5, a17, a5
||	mpyu4	.m2	b17, b27, b9:b8
||	or	.l2	b8, b7, b8
	rotl	.m1	a8, a27, a5
||	rotl	.m2	b5, b25, b7
||	swap4	.l1	a7, a31
||	stdw	.d1t1	a5:a4, *a23++[2]
||	stdw	.d2t2	b9:b8, *+b19[1]
	mpyu4	.m1x	a21, b16, a9:a8
||	mpyu4	.m2	b17, b27, b5:b4
||	or	.s2	b8, b7, b16
||	or	.l2	b9, b29, b17
||	or	.l1	a4, a29, a16
||	or	.s1	a5, a17, a17
	ldndw	.d2t2	*b21++[1], b17:b16
||	rotl	.m1	a9, a27, a17
||	rotl	.m2	b4, b25, b17
||	shl	.s1	a5, 8, a29
||	swap4	.l1x	b6, a9
; epilog
	mpyu4	.m2x	b27, a31, b9:b8
||	shl	.s2	b7, 8, b29
||	stdw	.d1t2	b17:b16, *-a23[1]
||	mpyu4	.m1	a9, a21, a5:a4
||	stdw	.d2t1	a17:a16, *b19++[2]
	ldndw	.d1t1	*a25++[1], a7:a6
||	swap4	.l1	a6, a31
||	shl	.s1	a17, 8, a17
||	shl	.s2	b17, 8, b7
||	swap4	.l2	b7, b17
||	or	.d2	b9, b29, b9
	ldndw	.d2t2	*b23++[1], b7:b6
||	mpyu4	.m1	a31, a21, a5:a4
||	or	.s1	a4, a29, a4
||	or	.l1	a5, a17, a5
||	mpyu4	.m2	b17, b27, b9:b8
||	or	.l2	b8, b7, b8
	rotl	.m1	a8, a27, a5
||	rotl	.m2	b5, b25, b7
||	swap4	.l1	a7, a31
||	stdw	.d1t1	a5:a4, *a23++[2]
||	stdw	.d2t2	b9:b8, *+b19[1]
	mpyu4	.m1x	a21, b16, a9:a8
||	mpyu4	.m2	b17, b27, b5:b4
||	or	.s2	b8, b7, b16
||	or	.l2	b9, b29, b17
||	or	.l1	a4, a29, a16
||	or	.s1	a5, a17, a17
	rotl	.m1	a9, a27, a17
||	rotl	.m2	b4, b25, b17
||	shl	.s1	a5, 8, a29
||	swap4	.l1x	b6, a9
	mpyu4	.m2x	b27, a31, b9:b8
||	shl	.s2	b7, 8, b29
||	stdw	.d1t2	b17:b16, *-a23[1]
||	mpyu4	.m1	a9, a21, a5:a4
||	stdw	.d2t1	a17:a16, *b19++[2]
	swap4	.l1	a6, a31
||	shl	.s1	a17, 8, a17
||	shl	.s2	b17, 8, b7
||	swap4	.l2	b7, b17
||	or	.d2	b9, b29, b9
	mpyu4	.m1	a31, a21, a5:a4
||	or	.s1	a4, a29, a4
||	or	.l1	a5, a17, a5
||	mpyu4	.m2	b17, b27, b9:b8
||	or	.l2	b8, b7, b8
	rotl	.m1	a8, a27, a5
||	rotl	.m2	b5, b25, b7
||	swap4	.l1	a7, a31
||	stdw	.d1t1	a5:a4, *a23++[2]
||	stdw	.d2t2	b9:b8, *+b19[1]
	or	.s2	b8, b7, b16
||	or	.l2	b9, b29, b17
||	or	.l1	a4, a29, a16
||	or	.s1	a5, a17, a17
	rotl	.m1	a9, a27, a17
||	rotl	.m2	b4, b25, b17
||	shl	.s1	a5, 8, a29
||	swap4	.l1x	b6, a9
	mpyu4	.m2x	b27, a31, b9:b8
||	shl	.s2	b7, 8, b29
||	stdw	.d1t2	b17:b16, *-a23[1]
||	mpyu4	.m1	a9, a21, a5:a4
||	stdw	.d2t1	a17:a16, *b19++[2]
	shl	.s1	a17, 8, a17
||	shl	.s2	b17, 8, b7
||	or	.d2	b9, b29, b9
	or	.s1	a4, a29, a4
||	or	.l1	a5, a17, a5
||	or	.l2	b8, b7, b8
	stdw	.d1t1	a5:a4, *a23++[2]
||	stdw	.d2t2	b9:b8, *+b19[1]
	or	.s2	b8, b7, b16
||	or	.l2	b9, b29, b17
||	or	.l1	a4, a29, a16
||	or	.s1	a5, a17, a17
	nop	1
	stdw	.d1t2	b17:b16, *-a23[1]
||	stdw	.d2t1	a17:a16, *b19++[2]
.Ldone_k_rp_3:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	8, b15
	nop	1
.Lflat_k_rp_3:		; n < 5
	add	.l1x	-2, b2, a19
.Lfl_k_rp_3:
	nop	5
	ldndw	.d2t2	*b21++[1], b17:b16
	nop	1
	ldndw	.d1t1	*a25++[1], a7:a6
	ldndw	.d2t2	*b23++[1], b7:b6
	nop	1
	mpyu4	.m1x	a21, b16, a9:a8
||	mpyu4	.m2	b17, b27, b5:b4
	nop	2
	swap4	.l1	a6, a31
||	swap4	.l2	b7, b17
	mpyu4	.m1	a31, a21, a5:a4
||	mpyu4	.m2	b17, b27, b9:b8
	rotl	.m1	a8, a27, a5
||	rotl	.m2	b5, b25, b7
||	swap4	.l1	a7, a31
	nop	1
	rotl	.m1	a9, a27, a17
||	rotl	.m2	b4, b25, b17
||	shl	.s1	a5, 8, a29
||	swap4	.l1x	b6, a9
	mpyu4	.m2x	b27, a31, b9:b8
||	shl	.s2	b7, 8, b29
||	mpyu4	.m1	a9, a21, a5:a4
	shl	.s1	a17, 8, a17
||	shl	.s2	b17, 8, b7
||	or	.d2	b9, b29, b9
	or	.s1	a4, a29, a4
||	or	.l1	a5, a17, a5
||	or	.l2	b8, b7, b8
	stdw	.d1t1	a5:a4, *a23++[2]
||	stdw	.d2t2	b9:b8, *+b19[1]
||	bdec	.s1	.Lfl_k_rp_3, a19
	or	.s2	b8, b7, b16
||	or	.l2	b9, b29, b17
||	or	.l1	a4, a29, a16
||	or	.s1	a5, a17, a17
	nop	1
	stdw	.d1t2	b17:b16, *-a23[1]
||	stdw	.d2t1	a17:a16, *b19++[2]
	nop	2
	b	.s2	.Ldone_k_rp_3
	nop	5

; k_fl_0: 70 instructions, 9 cycles per iteration (the units allow 9), 4 iterations overlap
;   k: ym yo yk cm co ck pa pb pc qa qb h0 h1 h2 h3
	.global	k_fl_0
	.section .text.k_fl_0,"ax",@progbits
	.align	5
k_fl_0:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-32, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	4, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	stw	.d2t2	b3, *+b15[3]
	stw	.d2t2	b10, *+b15[4]
	stw	.d2t2	b11, *+b15[5]
	stw	.d2t2	b12, *+b15[6]
	stw	.d2t2	b13, *+b15[7]
	ldw	.d1t1	*+a0[0], a25
||	ldw	.d2t2	*+b1[1], b30
	ldw	.d1t1	*+a0[1], a1
||	ldw	.d2t2	*+b1[2], b29
	ldw	.d1t1	*+a0[2], a28
||	ldw	.d2t2	*+b1[3], b13
	ldw	.d1t1	*+a0[3], a30
||	ldw	.d2t2	*+b1[5], b31
	ldw	.d1t1	*+a0[4], a3
||	ldw	.d2t2	*+b1[10], b11
	ldw	.d1t1	*+a0[5], a29
||	ldw	.d2t2	*+b1[11], b27
	ldw	.d1t1	*+a0[6], a26
||	ldw	.d2t2	*+b1[12], b28
	ldw	.d1t1	*+a0[8], a31
||	ldw	.d2t2	*+b1[14], b26
	ldw	.d1t1	*+a0[13], a24
||	ldw	.d2t2	*+b1[7], b0
	ldw	.d1t1	*+a0[9], a0
||	ldw	.d2t2	*+b1[0], b1
||	[b0]	b	.s2	.Lflat_k_fl_0
	nop	4
	add	.l1x	-5, b2, a27
	nop	3
	ldndw	.d2t1	*b0++[1], a7:a6
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
	nop	1
	ldndw	.d1t2	*a26++[1], b21:b20
	nop	2
	ldndw	.d1t2	*a31++[1], b23:b22
	nop	1
	add	.d2x	b20, a7, b10
||	mpyu4	.m2	b20, b1, b17:b16
	add	.d2x	b21, a6, b21
||	mpyu4	.m1x	a25, b21, a19:a18
||	mpyu4	.m2x	b1, a6, b25:b24
	ldndw	.d2t1	*b0++[1], a7:a6
||	mpyu4	.m1	a7, a25, a23:a22
	add	.d2	b10, b22, b21
||	add	.s2	b21, b23, b25
	ldndw	.d1t2	*a26++[1], b21:b20
||	add	.s2	b27, b21, b27
||	add	.d2	b28, b25, b28
||	mpyu4	.m1x	a30, b22, a9:a8
	add2	.l2	b17, b30, b22
||	add2	.s1	a18, a1, a7
||	add2	.s2	b24, b30, b17
	add	.s2	b26, b28, b26
||	mpyu4	.m2	b23, b13, b9:b8
||	mpy2	.m1	a7, a28, a5:a4
||	add2	.l2	b25, b30, b3
||	add2	.s1	a22, a1, a18
	ldndw	.d1t2	*a31++[1], b23:b22
||	add2	.d2	b16, b30, b23
||	mpy2	.m2	b17, b29, b5:b4
	add2	.d1	a9, a3, a9
||	mpy2	.m2	b22, b29, b7:b6
	add	.d2x	b20, a7, b10
||	add	.d1x	a24, b27, a24
||	mpyu4	.m2	b20, b1, b17:b16
||	add2	.s1	a19, a1, a21
||	mpy2	.m1	a18, a28, a17:a16
	add	.d2x	b21, a6, b21
||	add2	.d1	a8, a3, a8
||	mpyu4	.m1x	a25, b21, a19:a18
||	mpyu4	.m2x	b1, a6, b25:b24
||	add2	.s1	a23, a1, a2
	ldndw	.d2t1	*b0++[1], a7:a6
||	add2	.d1x	a3, b8, a17
||	mpy2	.m2	b23, b29, b21:b20
||	mpyu4	.m1	a7, a25, a23:a22
	add	.d2	b10, b22, b21
||	add	.s2	b21, b23, b25
||	mpy2	.m2x	b31, a9, b19:b18
||	mpy2	.m1	a17, a29, a21:a20
	ldndw	.d1t2	*a26++[1], b21:b20
||	add	.s2	b27, b21, b27
||	add	.d2	b28, b25, b28
||	mpyu4	.m1x	a30, b22, a9:a8
||	mpy2	.m2x	b31, a8, b17:b16
	add2	.l2	b17, b30, b22
||	add2	.s1	a18, a1, a7
||	mpy2	.m1	a21, a28, a17:a16
||	add2	.s2	b24, b30, b17
||	mpy2	.m2	b3, b29, b7:b6
	add	.s2	b26, b28, b26
||	mpyu4	.m2	b23, b13, b9:b8
||	add2	.l1x	a3, b9, a9
||	mpy2	.m1	a7, a28, a5:a4
||	add2	.l2	b25, b30, b3
||	add2	.s1	a22, a1, a18
	ldndw	.d1t2	*a31++[1], b23:b22
||	mpy2	.m1	a9, a29, a19:a18
||	add2	.d2	b16, b30, b23
||	packh2	.s2	b7, b19, b12
||	packh2	.l2	b6, b18, b25
||	packh2	.l1	a4, a20, a22
||	mpy2	.m2	b17, b29, b5:b4
||	packh2	.s1	a16, a20, a4
.Lloop_k_fl_0:
	add2	.d1	a9, a3, a9
||	packh2	.l2	b21, b17, b24
||	packh2	.s2	b20, b16, b22
||	mpy2	.m2	b22, b29, b7:b6
||	packh2	.l1	a5, a21, a2
||	packh2	.s1	a17, a21, a5
||	mpy2	.m1	a2, a28, a23:a22
	add	.d2x	b20, a7, b10
||	add	.d1x	a24, b27, a24
||	mpyu4	.m2	b20, b1, b17:b16
||	add2	.s1	a19, a1, a21
||	packh2	.s2	b5, b17, b18
||	packh2	.l2	b6, b18, b20
||	mpy2	.m1	a18, a28, a17:a16
||	packl4	.l1	a5, a4, a20
	add	.d2x	b21, a6, b21
||	add2	.d1	a8, a3, a8
||	packl4	.l2	b12, b25, b17
||	mpyu4	.m1x	a25, b21, a19:a18
||	packl4	.l1	a2, a22, a6
||	mpyu4	.m2x	b1, a6, b25:b24
||	packh2	.s2	b4, b16, b25
||	add2	.s1	a23, a1, a2
	ldndw	.d2t1	*b0++[1], a7:a6
||	add2	.d1x	a3, b8, a17
||	mpy2	.m2	b23, b29, b21:b20
||	packl4	.l2	b24, b22, b16
||	packh2	.l1	a17, a19, a7
||	packh2	.s2	b7, b19, b19
||	mpyu4	.m1	a7, a25, a23:a22
||	bdec	.s1	.Lloop_k_fl_0, a27
	add	.d2	b10, b22, b21
||	add	.s2	b21, b23, b25
||	mpy2	.m2x	b31, a9, b19:b18
||	mpy2	.m1	a17, a29, a21:a20
||	packh2	.l1	a16, a18, a19
||	stdw	.d1t2	b17:b16, *a0++[2]
||	packl4	.l2	b18, b25, b18
||	packh2	.s1	a23, a19, a9
	ldndw	.d1t2	*a26++[1], b21:b20
||	add	.s2	b27, b21, b27
||	add	.d2	b28, b25, b28
||	mpyu4	.m1x	a30, b22, a9:a8
||	mpy2	.m2x	b31, a8, b17:b16
||	packl4	.l1	a7, a19, a7
||	packl4	.l2	b19, b20, b19
||	packh2	.s1	a22, a18, a23
	add2	.l2	b17, b30, b22
||	add2	.s1	a18, a1, a7
||	mpy2	.m1	a21, a28, a17:a16
||	stdw	.d1t1	a7:a6, *-a0[1]
||	add2	.s2	b24, b30, b17
||	mpy2	.m2	b3, b29, b7:b6
||	packl4	.l1	a9, a23, a21
||	stdw	.d2t2	b19:b18, *b11++[2]
	add	.s2	b26, b28, b26
||	mpyu4	.m2	b23, b13, b9:b8
||	add2	.l1x	a3, b9, a9
||	mpy2	.m1	a7, a28, a5:a4
||	add2	.l2	b25, b30, b3
||	add2	.s1	a22, a1, a18
||	stdw	.d2t1	a21:a20, *-b11[1]
	ldndw	.d1t2	*a31++[1], b23:b22
||	mpy2	.m1	a9, a29, a19:a18
||	add2	.d2	b16, b30, b23
||	packh2	.s2	b7, b19, b12
||	packh2	.l2	b6, b18, b25
||	packh2	.l1	a4, a20, a22
||	mpy2	.m2	b17, b29, b5:b4
||	packh2	.s1	a16, a20, a4
; epilog
	add2	.d1	a9, a3, a9
||	packh2	.l2	b21, b17, b24
||	packh2	.s2	b20, b16, b22
||	mpy2	.m2	b22, b29, b7:b6
||	packh2	.l1	a5, a21, a2
||	packh2	.s1	a17, a21, a5
||	mpy2	.m1	a2, a28, a23:a22
	add	.d2x	b20, a7, b10
||	add	.d1x	a24, b27, a24
||	mpyu4	.m2	b20, b1, b17:b16
||	add2	.s1	a19, a1, a21
||	packh2	.s2	b5, b17, b18
||	packh2	.l2	b6, b18, b20
||	mpy2	.m1	a18, a28, a17:a16
||	packl4	.l1	a5, a4, a20
	add	.d2x	b21, a6, b21
||	add2	.d1	a8, a3, a8
||	packl4	.l2	b12, b25, b17
||	mpyu4	.m1x	a25, b21, a19:a18
||	packl4	.l1	a2, a22, a6
||	mpyu4	.m2x	b1, a6, b25:b24
||	packh2	.s2	b4, b16, b25
||	add2	.s1	a23, a1, a2
	add2	.d1x	a3, b8, a17
||	mpy2	.m2	b23, b29, b21:b20
||	packl4	.l2	b24, b22, b16
||	packh2	.l1	a17, a19, a7
||	packh2	.s2	b7, b19, b19
||	mpyu4	.m1	a7, a25, a23:a22
	add	.d2	b10, b22, b21
||	add	.s2	b21, b23, b25
||	mpy2	.m2x	b31, a9, b19:b18
||	mpy2	.m1	a17, a29, a21:a20
||	packh2	.l1	a16, a18, a19
||	stdw	.d1t2	b17:b16, *a0++[2]
||	packl4	.l2	b18, b25, b18
||	packh2	.s1	a23, a19, a9
	add	.s2	b27, b21, b27
||	add	.d2	b28, b25, b28
||	mpyu4	.m1x	a30, b22, a9:a8
||	mpy2	.m2x	b31, a8, b17:b16
||	packl4	.l1	a7, a19, a7
||	packl4	.l2	b19, b20, b19
||	packh2	.s1	a22, a18, a23
	add2	.l2	b17, b30, b22
||	add2	.s1	a18, a1, a7
||	mpy2	.m1	a21, a28, a17:a16
||	stdw	.d1t1	a7:a6, *-a0[1]
||	add2	.s2	b24, b30, b17
||	mpy2	.m2	b3, b29, b7:b6
||	packl4	.l1	a9, a23, a21
||	stdw	.d2t2	b19:b18, *b11++[2]
	add	.s2	b26, b28, b26
||	mpyu4	.m2	b23, b13, b9:b8
||	add2	.l1x	a3, b9, a9
||	mpy2	.m1	a7, a28, a5:a4
||	add2	.l2	b25, b30, b3
||	add2	.s1	a22, a1, a18
||	stdw	.d2t1	a21:a20, *-b11[1]
	mpy2	.m1	a9, a29, a19:a18
||	add2	.d2	b16, b30, b23
||	packh2	.s2	b7, b19, b12
||	packh2	.l2	b6, b18, b25
||	packh2	.l1	a4, a20, a22
||	mpy2	.m2	b17, b29, b5:b4
||	packh2	.s1	a16, a20, a4
	add2	.d1	a9, a3, a9
||	packh2	.l2	b21, b17, b24
||	packh2	.s2	b20, b16, b22
||	mpy2	.m2	b22, b29, b7:b6
||	packh2	.l1	a5, a21, a2
||	packh2	.s1	a17, a21, a5
||	mpy2	.m1	a2, a28, a23:a22
	add	.d1x	a24, b27, a24
||	add2	.s1	a19, a1, a21
||	packh2	.s2	b5, b17, b18
||	packh2	.l2	b6, b18, b20
||	mpy2	.m1	a18, a28, a17:a16
||	packl4	.l1	a5, a4, a20
	add2	.d1	a8, a3, a8
||	packl4	.l2	b12, b25, b17
||	packl4	.l1	a2, a22, a6
||	packh2	.s2	b4, b16, b25
||	add2	.s1	a23, a1, a2
	add2	.d1x	a3, b8, a17
||	mpy2	.m2	b23, b29, b21:b20
||	packl4	.l2	b24, b22, b16
||	packh2	.l1	a17, a19, a7
||	packh2	.s2	b7, b19, b19
	mpy2	.m2x	b31, a9, b19:b18
||	mpy2	.m1	a17, a29, a21:a20
||	packh2	.l1	a16, a18, a19
||	stdw	.d1t2	b17:b16, *a0++[2]
||	packl4	.l2	b18, b25, b18
||	packh2	.s1	a23, a19, a9
	mpy2	.m2x	b31, a8, b17:b16
||	packl4	.l1	a7, a19, a7
||	packl4	.l2	b19, b20, b19
||	packh2	.s1	a22, a18, a23
	mpy2	.m1	a21, a28, a17:a16
||	stdw	.d1t1	a7:a6, *-a0[1]
||	mpy2	.m2	b3, b29, b7:b6
||	packl4	.l1	a9, a23, a21
||	stdw	.d2t2	b19:b18, *b11++[2]
	add2	.l1x	a3, b9, a9
||	stdw	.d2t1	a21:a20, *-b11[1]
	mpy2	.m1	a9, a29, a19:a18
||	packh2	.s2	b7, b19, b12
||	packh2	.l2	b6, b18, b25
||	packh2	.l1	a4, a20, a22
||	packh2	.s1	a16, a20, a4
	packh2	.l2	b21, b17, b24
||	packh2	.s2	b20, b16, b22
||	packh2	.l1	a5, a21, a2
||	packh2	.s1	a17, a21, a5
||	mpy2	.m1	a2, a28, a23:a22
	packh2	.s2	b5, b17, b18
||	packh2	.l2	b6, b18, b20
||	packl4	.l1	a5, a4, a20
	packl4	.l2	b12, b25, b17
||	packl4	.l1	a2, a22, a6
||	packh2	.s2	b4, b16, b25
	packl4	.l2	b24, b22, b16
||	packh2	.l1	a17, a19, a7
||	packh2	.s2	b7, b19, b19
	packh2	.l1	a16, a18, a19
||	stdw	.d1t2	b17:b16, *a0++[2]
||	packl4	.l2	b18, b25, b18
||	packh2	.s1	a23, a19, a9
	packl4	.l1	a7, a19, a7
||	packl4	.l2	b19, b20, b19
||	packh2	.s1	a22, a18, a23
	stdw	.d1t1	a7:a6, *-a0[1]
||	packl4	.l1	a9, a23, a21
||	stdw	.d2t2	b19:b18, *b11++[2]
	stdw	.d2t1	a21:a20, *-b11[1]
.Ldone_k_fl_0:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	stw	.d2t2	b27, *+b2[11]
	stw	.d2t2	b28, *+b2[12]
	stw	.d2t1	a24, *+b2[13]
	stw	.d2t2	b26, *+b2[14]
	ldw	.d2t2	*+b15[3], b3
	ldw	.d2t2	*+b15[4], b10
	ldw	.d2t2	*+b15[5], b11
	ldw	.d2t2	*+b15[6], b12
	ldw	.d2t2	*+b15[7], b13
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	32, b15
	nop	1
.Lflat_k_fl_0:		; n < 4
	add	.l1x	-2, b2, a27
.Lfl_k_fl_0:
	nop	3
	ldndw	.d2t1	*b0++[1], a7:a6
	nop	1
	ldndw	.d1t2	*a26++[1], b21:b20
	nop	2
	ldndw	.d1t2	*a31++[1], b23:b22
	nop	1
	add	.d2x	b20, a7, b10
||	mpyu4	.m2	b20, b1, b17:b16
	add	.d2x	b21, a6, b21
||	mpyu4	.m1x	a25, b21, a19:a18
||	mpyu4	.m2x	b1, a6, b25:b24
	mpyu4	.m1	a7, a25, a23:a22
	add	.d2	b10, b22, b21
||	add	.s2	b21, b23, b25
	add	.s2	b27, b21, b27
||	add	.d2	b28, b25, b28
||	mpyu4	.m1x	a30, b22, a9:a8
	add2	.l2	b17, b30, b22
||	add2	.s1	a18, a1, a7
||	add2	.s2	b24, b30, b17
	add	.s2	b26, b28, b26
||	mpyu4	.m2	b23, b13, b9:b8
||	mpy2	.m1	a7, a28, a5:a4
||	add2	.l2	b25, b30, b3
||	add2	.s1	a22, a1, a18
	add2	.d2	b16, b30, b23
||	mpy2	.m2	b17, b29, b5:b4
	add2	.d1	a9, a3, a9
||	mpy2	.m2	b22, b29, b7:b6
	add	.d1x	a24, b27, a24
||	add2	.s1	a19, a1, a21
||	mpy2	.m1	a18, a28, a17:a16
	add2	.d1	a8, a3, a8
||	add2	.s1	a23, a1, a2
	add2	.d1x	a3, b8, a17
||	mpy2	.m2	b23, b29, b21:b20
	mpy2	.m2x	b31, a9, b19:b18
||	mpy2	.m1	a17, a29, a21:a20
	mpy2	.m2x	b31, a8, b17:b16
	mpy2	.m1	a21, a28, a17:a16
||	mpy2	.m2	b3, b29, b7:b6
	add2	.l1x	a3, b9, a9
	mpy2	.m1	a9, a29, a19:a18
||	packh2	.s2	b7, b19, b12
||	packh2	.l2	b6, b18, b25
||	packh2	.l1	a4, a20, a22
||	packh2	.s1	a16, a20, a4
	packh2	.l2	b21, b17, b24
||	packh2	.s2	b20, b16, b22
||	packh2	.l1	a5, a21, a2
||	packh2	.s1	a17, a21, a5
||	mpy2	.m1	a2, a28, a23:a22
	packh2	.s2	b5, b17, b18
||	packh2	.l2	b6, b18, b20
||	packl4	.l1	a5, a4, a20
	packl4	.l2	b12, b25, b17
||	packl4	.l1	a2, a22, a6
||	packh2	.s2	b4, b16, b25
||	bdec	.s1	.Lfl_k_fl_0, a27
	packl4	.l2	b24, b22, b16
||	packh2	.l1	a17, a19, a7
||	packh2	.s2	b7, b19, b19
	packh2	.l1	a16, a18, a19
||	stdw	.d1t2	b17:b16, *a0++[2]
||	packl4	.l2	b18, b25, b18
||	packh2	.s1	a23, a19, a9
	packl4	.l1	a7, a19, a7
||	packl4	.l2	b19, b20, b19
||	packh2	.s1	a22, a18, a23
	stdw	.d1t1	a7:a6, *-a0[1]
||	packl4	.l1	a9, a23, a21
||	stdw	.d2t2	b19:b18, *b11++[2]
	stdw	.d2t1	a21:a20, *-b11[1]
	b	.s2	.Ldone_k_fl_0
	nop	5

; k_fl_1: 70 instructions, 9 cycles per iteration (the units allow 9), 5 iterations overlap
;   k: ym yo yk cm co ck pa pb pc qa qb h0 h1 h2 h3
	.global	k_fl_1
	.section .text.k_fl_1,"ax",@progbits
	.align	5
k_fl_1:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-48, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	5, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	stw	.d2t1	a10, *+b15[3]
	stw	.d2t1	a11, *+b15[4]
	stw	.d2t1	a12, *+b15[5]
	stw	.d2t1	a13, *+b15[6]
	stw	.d2t1	a15, *+b15[7]
	stw	.d2t2	b3, *+b15[8]
	stw	.d2t2	b10, *+b15[9]
	stw	.d2t2	b11, *+b15[10]
	stw	.d2t2	b12, *+b15[11]
	stw	.d2t2	b13, *+b15[12]
	ldw	.d2t2	*+b1[0], b29
	ldw	.d1t1	*+a0[0], a25
||	ldw	.d2t2	*+b1[1], b31
	ldw	.d1t1	*+a0[1], a27
||	ldw	.d2t2	*+b1[3], b3
	ldw	.d1t1	*+a0[2], a29
||	ldw	.d2t2	*+b1[4], b26
	ldw	.d1t1	*+a0[5], a1
||	ldw	.d2t2	*+b1[5], b30
	ldw	.d1t1	*+a0[7], a26
||	ldw	.d2t2	*+b1[8], b27
	ldw	.d1t1	*+a0[9], a28
||	ldw	.d2t2	*+b1[10], b11
	ldw	.d1t1	*+a0[11], a24
||	ldw	.d2t2	*+b1[13], b28
	ldw	.d1t1	*+a0[12], a3
||	ldw	.d2t2	*+b1[6], b0
	ldw	.d1t1	*+a0[14], a31
||	ldw	.d2t2	*+b1[2], b1
||	[b0]	b	.s2	.Lflat_k_fl_1
	nop	4
	add	.l1x	-6, b2, a30
	nop	6
	ldndw	.d1t1	*a26++[1], a17:a16
||	nop
	ldndw	.d2t1	*b0++[1], a21:a20
	nop	1
	ldndw	.d2t2	*b27++[1], b21:b20
	nop	1
	mpyu4	.m2x	b29, a17, b5:b4
	add	.l1	a20, a17, a12
||	mpyu4	.m1	a20, a25, a17:a16
	nop	1
	add	.d1	a21, a16, a7
||	mpyu4	.m1	a16, a25, a19:a18
	ldndw	.d1t1	*a26++[1], a17:a16
||	mpyu4	.m2x	b29, a21, b19:b18
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a7, b21, a21
||	mpyu4	.m2	b20, b3, b21:b20
	add	.s1	a3, a21, a3
||	mpyu4	.m2	b21, b3, b23:b22
	ldndw	.d2t2	*b27++[1], b21:b20
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
	add	.s1	a31, a3, a31
||	add2	.d1	a16, a27, a13
	add	.s1x	a24, b10, a24
||	add2	.d2	b19, b31, b19
||	mpyu4	.m2x	b29, a17, b5:b4
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	add2	.d1	a19, a27, a0
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a7
||	mpyu4	.m1	a16, a25, a19:a18
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b25:b24
	ldndw	.d1t1	*a26++[1], a17:a16
||	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	mpy2	.m1	a15, a29, a5:a4
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a7, b21, a21
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	add2	.s2	b18, b31, b20
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a21, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b23, b25, b21
||	packh2	.l2	b22, b24, b17
	ldndw	.d2t2	*b27++[1], b21:b20
||	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packh2	.s2	b22, b24, b7
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b21, b17, b17
	add	.s1x	a24, b10, a24
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	mpyu4	.m2x	b29, a17, b5:b4
||	packh2	.s2	b23, b25, b25
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
||	packl4	.l2	b25, b7, b9
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a9, a23, a20
||	packh2	.l1	a8, a22, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a7
||	packh2	.s1	a19, a7, a10
||	packh2	.l2	b7, b25, b23
||	packh2	.s2	b6, b24, b25
||	mpyu4	.m1	a16, a25, a19:a18
||	packh2	.l1	a19, a5, a5
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b25:b24
	ldndw	.d1t1	*a26++[1], a17:a16
||	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	packl4	.l2	b23, b25, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a18, a4, a15
||	packh2	.s1	a8, a22, a19
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a7, b21, a21
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a18, a6, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a9, a23, a9
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a21, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b23, b25, b21
||	packh2	.l2	b22, b24, b17
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a9, a19, a9
.Lloop_k_fl_1:
	ldndw	.d2t2	*b27++[1], b21:b20
||	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packl4	.l1	a5, a15, a8
||	packh2	.l2x	b7, a7, b22
||	packh2	.s2	b22, b24, b7
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b21, b17, b17
||	packh2	.s2x	b6, a6, b6
||	stdw	.d2t1	a9:a8, *b11++[2]
	add	.s1x	a24, b10, a24
||	packl4	.l1	a20, a11, a9
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	mpyu4	.m2x	b29, a17, b5:b4
||	packl4	.l2	b22, b6, b8
||	packh2	.s2	b23, b25, b25
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
||	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b25, b7, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
||	bdec	.s1	.Lloop_k_fl_1, a30
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a9, a23, a20
||	packh2	.l1	a8, a22, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a7
||	packh2	.s1	a19, a7, a10
||	packh2	.l2	b7, b25, b23
||	packh2	.s2	b6, b24, b25
||	mpyu4	.m1	a16, a25, a19:a18
||	packh2	.l1	a19, a5, a5
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b25:b24
	ldndw	.d1t1	*a26++[1], a17:a16
||	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	packl4	.l2	b23, b25, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a18, a4, a15
||	packh2	.s1	a8, a22, a19
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a7, b21, a21
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a18, a6, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a9, a23, a9
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a21, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b23, b25, b21
||	packh2	.l2	b22, b24, b17
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a9, a19, a9
; epilog
	ldndw	.d2t2	*b27++[1], b21:b20
||	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packl4	.l1	a5, a15, a8
||	packh2	.l2x	b7, a7, b22
||	packh2	.s2	b22, b24, b7
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b21, b17, b17
||	packh2	.s2x	b6, a6, b6
||	stdw	.d2t1	a9:a8, *b11++[2]
	add	.s1x	a24, b10, a24
||	packl4	.l1	a20, a11, a9
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	mpyu4	.m2x	b29, a17, b5:b4
||	packl4	.l2	b22, b6, b8
||	packh2	.s2	b23, b25, b25
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
||	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b25, b7, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a9, a23, a20
||	packh2	.l1	a8, a22, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a7
||	packh2	.s1	a19, a7, a10
||	packh2	.l2	b7, b25, b23
||	packh2	.s2	b6, b24, b25
||	mpyu4	.m1	a16, a25, a19:a18
||	packh2	.l1	a19, a5, a5
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b25:b24
	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	packl4	.l2	b23, b25, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a18, a4, a15
||	packh2	.s1	a8, a22, a19
	add	.l2x	b20, a12, b10
||	add	.d1x	a7, b21, a21
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a18, a6, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a9, a23, a9
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a21, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b23, b25, b21
||	packh2	.l2	b22, b24, b17
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a9, a19, a9
	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packl4	.l1	a5, a15, a8
||	packh2	.l2x	b7, a7, b22
||	packh2	.s2	b22, b24, b7
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b21, b17, b17
||	packh2	.s2x	b6, a6, b6
||	stdw	.d2t1	a9:a8, *b11++[2]
	add	.s1x	a24, b10, a24
||	packl4	.l1	a20, a11, a9
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	packl4	.l2	b22, b6, b8
||	packh2	.s2	b23, b25, b25
	add2	.s2	b23, b26, b19
||	mpy2	.m2	b19, b1, b25:b24
||	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b25, b7, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a9, a23, a20
||	packh2	.l1	a8, a22, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	packh2	.s1	a19, a7, a10
||	packh2	.l2	b7, b25, b23
||	packh2	.s2	b6, b24, b25
||	packh2	.l1	a19, a5, a5
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b25:b24
	add2	.s2	b22, b26, b12
||	packl4	.l2	b23, b25, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a18, a4, a15
||	packh2	.s1	a8, a22, a19
	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a18, a6, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a9, a23, a9
	add	.d2x	b28, a24, b28
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b23, b25, b21
||	packh2	.l2	b22, b24, b17
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a9, a19, a9
	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	packl4	.l1	a5, a15, a8
||	packh2	.l2x	b7, a7, b22
||	packh2	.s2	b22, b24, b7
	mpy2	.m1x	a1, b8, a19:a18
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b21, b17, b17
||	packh2	.s2x	b6, a6, b6
||	stdw	.d2t1	a9:a8, *b11++[2]
	packl4	.l1	a20, a11, a9
||	mpy2	.m1	a0, a29, a23:a22
||	packl4	.l2	b22, b6, b8
||	packh2	.s2	b23, b25, b25
	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b25, b7, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
	packh2	.s1	a9, a23, a20
||	packh2	.l1	a8, a22, a11
||	mpy2	.m1x	a29, b13, a7:a6
	packh2	.s1	a19, a7, a10
||	packh2	.l2	b7, b25, b23
||	packh2	.s2	b6, b24, b25
||	packh2	.l1	a19, a5, a5
	packl4	.l2	b23, b25, b16
||	packh2	.l1	a18, a4, a15
||	packh2	.s1	a8, a22, a19
	packh2	.s1	a18, a6, a13
||	packh2	.l1	a9, a23, a9
	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a9, a19, a9
	packl4	.l1	a5, a15, a8
||	packh2	.l2x	b7, a7, b22
	packl4	.l1	a10, a13, a8
||	packh2	.s2x	b6, a6, b6
||	stdw	.d2t1	a9:a8, *b11++[2]
	packl4	.l1	a20, a11, a9
||	packl4	.l2	b22, b6, b8
	stdw	.d1t1	a9:a8, *a28++[2]
||	stdw	.d2t2	b9:b8, *-b11[1]
.Ldone_k_fl_1:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	stw	.d2t1	a24, *+b2[11]
	stw	.d2t1	a3, *+b2[12]
	stw	.d2t2	b28, *+b2[13]
	stw	.d2t1	a31, *+b2[14]
	ldw	.d2t1	*+b15[3], a10
	ldw	.d2t1	*+b15[4], a11
	ldw	.d2t1	*+b15[5], a12
	ldw	.d2t1	*+b15[6], a13
	ldw	.d2t1	*+b15[7], a15
	ldw	.d2t2	*+b15[8], b3
	ldw	.d2t2	*+b15[9], b10
	ldw	.d2t2	*+b15[10], b11
	ldw	.d2t2	*+b15[11], b12
	ldw	.d2t2	*+b15[12], b13
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	48, b15
	nop	1
.Lflat_k_fl_1:		; n < 5
	add	.l1x	-2, b2, a30
.Lfl_k_fl_1:
	nop	6
	ldndw	.d1t1	*a26++[1], a17:a16
	ldndw	.d2t1	*b0++[1], a21:a20
	nop	1
	ldndw	.d2t2	*b27++[1], b21:b20
	nop	1
	mpyu4	.m2x	b29, a17, b5:b4
	add	.l1	a20, a17, a12
||	mpyu4	.m1	a20, a25, a17:a16
	nop	1
	add	.d1	a21, a16, a7
||	mpyu4	.m1	a16, a25, a19:a18
	mpyu4	.m2x	b29, a21, b19:b18
	add	.l2x	b20, a12, b10
||	add	.d1x	a7, b21, a21
||	mpyu4	.m2	b20, b3, b21:b20
	add	.s1	a3, a21, a3
||	mpyu4	.m2	b21, b3, b23:b22
	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
	add	.s1	a31, a3, a31
||	add2	.d1	a16, a27, a13
	add	.s1x	a24, b10, a24
||	add2	.d2	b19, b31, b19
	add2	.s2	b23, b26, b19
||	mpy2	.m2	b19, b1, b25:b24
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	add2	.d1	a19, a27, a0
||	add2	.l2	b5, b31, b5
	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b25:b24
	add2	.s2	b22, b26, b12
||	mpy2	.m1	a15, a29, a5:a4
	mpy2	.m1	a13, a29, a7:a6
||	add2	.s2	b18, b31, b20
	add	.d2x	b28, a24, b28
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b23, b25, b21
||	packh2	.l2	b22, b24, b17
	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	packh2	.s2	b22, b24, b7
	mpy2	.m1x	a1, b8, a19:a18
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b21, b17, b17
	mpy2	.m1	a0, a29, a23:a22
||	packh2	.s2	b23, b25, b25
	packl4	.l2	b25, b7, b9
	packh2	.s1	a9, a23, a20
||	packh2	.l1	a8, a22, a11
||	mpy2	.m1x	a29, b13, a7:a6
	packh2	.s1	a19, a7, a10
||	packh2	.l2	b7, b25, b23
||	packh2	.s2	b6, b24, b25
||	packh2	.l1	a19, a5, a5
	packl4	.l2	b23, b25, b16
||	packh2	.l1	a18, a4, a15
||	packh2	.s1	a8, a22, a19
	packh2	.s1	a18, a6, a13
||	packh2	.l1	a9, a23, a9
	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a9, a19, a9
||	bdec	.s1	.Lfl_k_fl_1, a30
	packl4	.l1	a5, a15, a8
||	packh2	.l2x	b7, a7, b22
	packl4	.l1	a10, a13, a8
||	packh2	.s2x	b6, a6, b6
||	stdw	.d2t1	a9:a8, *b11++[2]
	packl4	.l1	a20, a11, a9
||	packl4	.l2	b22, b6, b8
	stdw	.d1t1	a9:a8, *a28++[2]
||	stdw	.d2t2	b9:b8, *-b11[1]
	nop	1
	b	.s2	.Ldone_k_fl_1
	nop	5

; k_fl_2: 70 instructions, 9 cycles per iteration (the units allow 9), 4 iterations overlap
;   k: ym yo yk cm co ck pa pb pc qa qb h0 h1 h2 h3
	.global	k_fl_2
	.section .text.k_fl_2,"ax",@progbits
	.align	5
k_fl_2:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-32, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	4, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	stw	.d2t1	a11, *+b15[3]
	stw	.d2t2	b3, *+b15[4]
	stw	.d2t2	b10, *+b15[5]
	stw	.d2t2	b11, *+b15[6]
	stw	.d2t2	b12, *+b15[7]
	stw	.d2t2	b13, *+b15[8]
	ldw	.d1t1	*+a0[0], a24
||	ldw	.d2t2	*+b1[0], b29
	ldw	.d1t1	*+a0[1], a28
||	ldw	.d2t2	*+b1[1], b31
	ldw	.d1t1	*+a0[2], a26
||	ldw	.d2t2	*+b1[3], b3
	ldw	.d1t1	*+a0[3], a30
||	ldw	.d2t2	*+b1[5], b28
	ldw	.d1t1	*+a0[4], a25
||	ldw	.d2t2	*+b1[7], b13
	ldw	.d1t1	*+a0[5], a1
||	ldw	.d2t2	*+b1[10], b26
	ldw	.d1t1	*+a0[6], a27
||	ldw	.d2t2	*+b1[11], b11
	ldw	.d1t1	*+a0[8], a31
||	ldw	.d2t2	*+b1[14], b27
	ldw	.d1t1	*+a0[9], a2
||	ldw	.d2t2	*+b1[2], b0
	ldw	.d1t1	*+a0[13], a3
||	ldw	.d2t2	*+b1[12], b1
||	[b0]	b	.s2	.Lflat_k_fl_2
	nop	4
	add	.l1x	-5, b2, a29
	nop	3
	ldndw	.d2t1	*b13++[1], a7:a6
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
	nop	1
	ldndw	.d1t2	*a27++[1], b17:b16
	nop	2
	ldndw	.d1t2	*a31++[1], b23:b22
	nop	1
	add	.d2x	b16, a7, b19
||	mpyu4	.m2	b16, b29, b19:b18
	add	.d2x	b17, a6, b17
||	mpyu4	.m1x	a24, b17, a19:a18
||	mpyu4	.m2x	b29, a6, b25:b24
	ldndw	.d2t1	*b13++[1], a7:a6
||	mpyu4	.m1	a7, a24, a21:a20
	add	.d2	b19, b22, b17
||	add	.s2	b17, b23, b9
	ldndw	.d1t2	*a27++[1], b17:b16
||	add	.s2	b11, b17, b11
||	add	.d2	b1, b9, b1
||	mpyu4	.m1x	a30, b22, a23:a22
	add2	.l2	b19, b31, b19
||	add2	.s1	a18, a28, a7
||	add2	.s2	b24, b31, b22
	add	.s2	b27, b1, b27
||	mpyu4	.m2	b23, b3, b21:b20
||	mpy2	.m1	a7, a26, a5:a4
||	add2	.l2	b25, b31, b30
||	add2	.s1	a20, a28, a20
	ldndw	.d1t2	*a31++[1], b23:b22
||	add2	.d2	b18, b31, b23
||	mpy2	.m2	b22, b0, b5:b4
	add2	.d1	a23, a25, a11
||	mpy2	.m2	b19, b0, b7:b6
	add	.d2x	b16, a7, b19
||	add	.d1x	a3, b11, a3
||	mpyu4	.m2	b16, b29, b19:b18
||	add2	.s1	a19, a28, a9
||	mpy2	.m1	a20, a26, a17:a16
	add	.d2x	b17, a6, b17
||	add2	.d1	a22, a25, a23
||	mpyu4	.m1x	a24, b17, a19:a18
||	mpyu4	.m2x	b29, a6, b25:b24
||	add2	.s1	a21, a28, a0
	ldndw	.d2t1	*b13++[1], a7:a6
||	add2	.d1x	a25, b20, a7
||	mpy2	.m2	b23, b0, b17:b16
||	mpyu4	.m1	a7, a24, a21:a20
	add	.d2	b19, b22, b17
||	add	.s2	b17, b23, b9
||	mpy2	.m2x	b28, a11, b9:b8
||	mpy2	.m1	a7, a1, a9:a8
	ldndw	.d1t2	*a27++[1], b17:b16
||	add	.s2	b11, b17, b11
||	add	.d2	b1, b9, b1
||	mpyu4	.m1x	a30, b22, a23:a22
||	mpy2	.m2x	b28, a23, b7:b6
	add2	.l2	b19, b31, b19
||	add2	.s1	a18, a28, a7
||	mpy2	.m1	a9, a26, a17:a16
||	add2	.s2	b24, b31, b22
||	mpy2	.m2	b30, b0, b19:b18
	add	.s2	b27, b1, b27
||	mpyu4	.m2	b23, b3, b21:b20
||	add2	.l1x	a25, b21, a11
||	mpy2	.m1	a7, a26, a5:a4
||	add2	.l2	b25, b31, b30
||	add2	.s1	a20, a28, a20
	ldndw	.d1t2	*a31++[1], b23:b22
||	mpy2	.m1	a11, a1, a19:a18
||	add2	.d2	b18, b31, b23
||	packh2	.s2	b6, b8, b25
||	packh2	.l2	b7, b9, b10
||	packh2	.l1	a5, a9, a18
||	mpy2	.m2	b22, b0, b5:b4
||	packh2	.s1	a17, a9, a5
.Lloop_k_fl_2:
	add2	.d1	a23, a25, a11
||	packh2	.l2	b16, b6, b22
||	packh2	.s2	b17, b7, b24
||	mpy2	.m2	b19, b0, b7:b6
||	packh2	.l1	a4, a8, a23
||	packh2	.s1	a16, a8, a9
||	mpy2	.m1	a0, a26, a21:a20
	add	.d2x	b16, a7, b19
||	add	.d1x	a3, b11, a3
||	mpyu4	.m2	b16, b29, b19:b18
||	add2	.s1	a19, a28, a9
||	packh2	.s2	b4, b6, b12
||	packh2	.l2	b19, b9, b16
||	mpy2	.m1	a20, a26, a17:a16
||	packl4	.l1	a9, a5, a8
	add	.d2x	b17, a6, b17
||	add2	.d1	a22, a25, a23
||	packl4	.l2	b25, b10, b9
||	mpyu4	.m1x	a24, b17, a19:a18
||	packl4	.l1	a23, a18, a6
||	mpyu4	.m2x	b29, a6, b25:b24
||	packh2	.s2	b5, b7, b10
||	add2	.s1	a21, a28, a0
	ldndw	.d2t1	*b13++[1], a7:a6
||	add2	.d1x	a25, b20, a7
||	mpy2	.m2	b23, b0, b17:b16
||	packl4	.l2	b22, b24, b8
||	packh2	.l1	a16, a18, a22
||	packh2	.s2	b18, b8, b25
||	mpyu4	.m1	a7, a24, a21:a20
||	bdec	.s1	.Lloop_k_fl_2, a29
	add	.d2	b19, b22, b17
||	add	.s2	b17, b23, b9
||	mpy2	.m2x	b28, a11, b9:b8
||	mpy2	.m1	a7, a1, a9:a8
||	packh2	.l1	a17, a19, a7
||	stdw	.d1t2	b9:b8, *a2++[2]
||	packl4	.l2	b12, b10, b8
||	packh2	.s1	a20, a18, a11
	ldndw	.d1t2	*a27++[1], b17:b16
||	add	.s2	b11, b17, b11
||	add	.d2	b1, b9, b1
||	mpyu4	.m1x	a30, b22, a23:a22
||	mpy2	.m2x	b28, a23, b7:b6
||	packl4	.l1	a22, a7, a7
||	packl4	.l2	b25, b16, b9
||	packh2	.s1	a21, a19, a21
	add2	.l2	b19, b31, b19
||	add2	.s1	a18, a28, a7
||	mpy2	.m1	a9, a26, a17:a16
||	stdw	.d1t1	a7:a6, *-a2[1]
||	add2	.s2	b24, b31, b22
||	mpy2	.m2	b30, b0, b19:b18
||	packl4	.l1	a11, a21, a9
||	stdw	.d2t2	b9:b8, *b26++[2]
	add	.s2	b27, b1, b27
||	mpyu4	.m2	b23, b3, b21:b20
||	add2	.l1x	a25, b21, a11
||	mpy2	.m1	a7, a26, a5:a4
||	add2	.l2	b25, b31, b30
||	add2	.s1	a20, a28, a20
||	stdw	.d2t1	a9:a8, *-b26[1]
	ldndw	.d1t2	*a31++[1], b23:b22
||	mpy2	.m1	a11, a1, a19:a18
||	add2	.d2	b18, b31, b23
||	packh2	.s2	b6, b8, b25
||	packh2	.l2	b7, b9, b10
||	packh2	.l1	a5, a9, a18
||	mpy2	.m2	b22, b0, b5:b4
||	packh2	.s1	a17, a9, a5
; epilog
	add2	.d1	a23, a25, a11
||	packh2	.l2	b16, b6, b22
||	packh2	.s2	b17, b7, b24
||	mpy2	.m2	b19, b0, b7:b6
||	packh2	.l1	a4, a8, a23
||	packh2	.s1	a16, a8, a9
||	mpy2	.m1	a0, a26, a21:a20
	add	.d2x	b16, a7, b19
||	add	.d1x	a3, b11, a3
||	mpyu4	.m2	b16, b29, b19:b18
||	add2	.s1	a19, a28, a9
||	packh2	.s2	b4, b6, b12
||	packh2	.l2	b19, b9, b16
||	mpy2	.m1	a20, a26, a17:a16
||	packl4	.l1	a9, a5, a8
	add	.d2x	b17, a6, b17
||	add2	.d1	a22, a25, a23
||	packl4	.l2	b25, b10, b9
||	mpyu4	.m1x	a24, b17, a19:a18
||	packl4	.l1	a23, a18, a6
||	mpyu4	.m2x	b29, a6, b25:b24
||	packh2	.s2	b5, b7, b10
||	add2	.s1	a21, a28, a0
	add2	.d1x	a25, b20, a7
||	mpy2	.m2	b23, b0, b17:b16
||	packl4	.l2	b22, b24, b8
||	packh2	.l1	a16, a18, a22
||	packh2	.s2	b18, b8, b25
||	mpyu4	.m1	a7, a24, a21:a20
	add	.d2	b19, b22, b17
||	add	.s2	b17, b23, b9
||	mpy2	.m2x	b28, a11, b9:b8
||	mpy2	.m1	a7, a1, a9:a8
||	packh2	.l1	a17, a19, a7
||	stdw	.d1t2	b9:b8, *a2++[2]
||	packl4	.l2	b12, b10, b8
||	packh2	.s1	a20, a18, a11
	add	.s2	b11, b17, b11
||	add	.d2	b1, b9, b1
||	mpyu4	.m1x	a30, b22, a23:a22
||	mpy2	.m2x	b28, a23, b7:b6
||	packl4	.l1	a22, a7, a7
||	packl4	.l2	b25, b16, b9
||	packh2	.s1	a21, a19, a21
	add2	.l2	b19, b31, b19
||	add2	.s1	a18, a28, a7
||	mpy2	.m1	a9, a26, a17:a16
||	stdw	.d1t1	a7:a6, *-a2[1]
||	add2	.s2	b24, b31, b22
||	mpy2	.m2	b30, b0, b19:b18
||	packl4	.l1	a11, a21, a9
||	stdw	.d2t2	b9:b8, *b26++[2]
	add	.s2	b27, b1, b27
||	mpyu4	.m2	b23, b3, b21:b20
||	add2	.l1x	a25, b21, a11
||	mpy2	.m1	a7, a26, a5:a4
||	add2	.l2	b25, b31, b30
||	add2	.s1	a20, a28, a20
||	stdw	.d2t1	a9:a8, *-b26[1]
	mpy2	.m1	a11, a1, a19:a18
||	add2	.d2	b18, b31, b23
||	packh2	.s2	b6, b8, b25
||	packh2	.l2	b7, b9, b10
||	packh2	.l1	a5, a9, a18
||	mpy2	.m2	b22, b0, b5:b4
||	packh2	.s1	a17, a9, a5
	add2	.d1	a23, a25, a11
||	packh2	.l2	b16, b6, b22
||	packh2	.s2	b17, b7, b24
||	mpy2	.m2	b19, b0, b7:b6
||	packh2	.l1	a4, a8, a23
||	packh2	.s1	a16, a8, a9
||	mpy2	.m1	a0, a26, a21:a20
	add	.d1x	a3, b11, a3
||	add2	.s1	a19, a28, a9
||	packh2	.s2	b4, b6, b12
||	packh2	.l2	b19, b9, b16
||	mpy2	.m1	a20, a26, a17:a16
||	packl4	.l1	a9, a5, a8
	add2	.d1	a22, a25, a23
||	packl4	.l2	b25, b10, b9
||	packl4	.l1	a23, a18, a6
||	packh2	.s2	b5, b7, b10
||	add2	.s1	a21, a28, a0
	add2	.d1x	a25, b20, a7
||	mpy2	.m2	b23, b0, b17:b16
||	packl4	.l2	b22, b24, b8
||	packh2	.l1	a16, a18, a22
||	packh2	.s2	b18, b8, b25
	mpy2	.m2x	b28, a11, b9:b8
||	mpy2	.m1	a7, a1, a9:a8
||	packh2	.l1	a17, a19, a7
||	stdw	.d1t2	b9:b8, *a2++[2]
||	packl4	.l2	b12, b10, b8
||	packh2	.s1	a20, a18, a11
	mpy2	.m2x	b28, a23, b7:b6
||	packl4	.l1	a22, a7, a7
||	packl4	.l2	b25, b16, b9
||	packh2	.s1	a21, a19, a21
	mpy2	.m1	a9, a26, a17:a16
||	stdw	.d1t1	a7:a6, *-a2[1]
||	mpy2	.m2	b30, b0, b19:b18
||	packl4	.l1	a11, a21, a9
||	stdw	.d2t2	b9:b8, *b26++[2]
	add2	.l1x	a25, b21, a11
||	stdw	.d2t1	a9:a8, *-b26[1]
	mpy2	.m1	a11, a1, a19:a18
||	packh2	.s2	b6, b8, b25
||	packh2	.l2	b7, b9, b10
||	packh2	.l1	a5, a9, a18
||	packh2	.s1	a17, a9, a5
	packh2	.l2	b16, b6, b22
||	packh2	.s2	b17, b7, b24
||	packh2	.l1	a4, a8, a23
||	packh2	.s1	a16, a8, a9
||	mpy2	.m1	a0, a26, a21:a20
	packh2	.s2	b4, b6, b12
||	packh2	.l2	b19, b9, b16
||	packl4	.l1	a9, a5, a8
	packl4	.l2	b25, b10, b9
||	packl4	.l1	a23, a18, a6
||	packh2	.s2	b5, b7, b10
	packl4	.l2	b22, b24, b8
||	packh2	.l1	a16, a18, a22
||	packh2	.s2	b18, b8, b25
	packh2	.l1	a17, a19, a7
||	stdw	.d1t2	b9:b8, *a2++[2]
||	packl4	.l2	b12, b10, b8
||	packh2	.s1	a20, a18, a11
	packl4	.l1	a22, a7, a7
||	packl4	.l2	b25, b16, b9
||	packh2	.s1	a21, a19, a21
	stdw	.d1t1	a7:a6, *-a2[1]
||	packl4	.l1	a11, a21, a9
||	stdw	.d2t2	b9:b8, *b26++[2]
	stdw	.d2t1	a9:a8, *-b26[1]
.Ldone_k_fl_2:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	stw	.d2t2	b11, *+b2[11]
	stw	.d2t2	b1, *+b2[12]
	stw	.d2t1	a3, *+b2[13]
	stw	.d2t2	b27, *+b2[14]
	ldw	.d2t1	*+b15[3], a11
	ldw	.d2t2	*+b15[4], b3
	ldw	.d2t2	*+b15[5], b10
	ldw	.d2t2	*+b15[6], b11
	ldw	.d2t2	*+b15[7], b12
	ldw	.d2t2	*+b15[8], b13
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	32, b15
	nop	1
.Lflat_k_fl_2:		; n < 4
	add	.l1x	-2, b2, a29
.Lfl_k_fl_2:
	nop	3
	ldndw	.d2t1	*b13++[1], a7:a6
	nop	1
	ldndw	.d1t2	*a27++[1], b17:b16
	nop	2
	ldndw	.d1t2	*a31++[1], b23:b22
	nop	1
	add	.d2x	b16, a7, b19
||	mpyu4	.m2	b16, b29, b19:b18
	add	.d2x	b17, a6, b17
||	mpyu4	.m1x	a24, b17, a19:a18
||	mpyu4	.m2x	b29, a6, b25:b24
	mpyu4	.m1	a7, a24, a21:a20
	add	.d2	b19, b22, b17
||	add	.s2	b17, b23, b9
	add	.s2	b11, b17, b11
||	add	.d2	b1, b9, b1
||	mpyu4	.m1x	a30, b22, a23:a22
	add2	.l2	b19, b31, b19
||	add2	.s1	a18, a28, a7
||	add2	.s2	b24, b31, b22
	add	.s2	b27, b1, b27
||	mpyu4	.m2	b23, b3, b21:b20
||	mpy2	.m1	a7, a26, a5:a4
||	add2	.l2	b25, b31, b30
||	add2	.s1	a20, a28, a20
	add2	.d2	b18, b31, b23
||	mpy2	.m2	b22, b0, b5:b4
	add2	.d1	a23, a25, a11
||	mpy2	.m2	b19, b0, b7:b6
	add	.d1x	a3, b11, a3
||	add2	.s1	a19, a28, a9
||	mpy2	.m1	a20, a26, a17:a16
	add2	.d1	a22, a25, a23
||	add2	.s1	a21, a28, a0
	add2	.d1x	a25, b20, a7
||	mpy2	.m2	b23, b0, b17:b16
	mpy2	.m2x	b28, a11, b9:b8
||	mpy2	.m1	a7, a1, a9:a8
	mpy2	.m2x	b28, a23, b7:b6
	mpy2	.m1	a9, a26, a17:a16
||	mpy2	.m2	b30, b0, b19:b18
	add2	.l1x	a25, b21, a11
	mpy2	.m1	a11, a1, a19:a18
||	packh2	.s2	b6, b8, b25
||	packh2	.l2	b7, b9, b10
||	packh2	.l1	a5, a9, a18
||	packh2	.s1	a17, a9, a5
	packh2	.l2	b16, b6, b22
||	packh2	.s2	b17, b7, b24
||	packh2	.l1	a4, a8, a23
||	packh2	.s1	a16, a8, a9
||	mpy2	.m1	a0, a26, a21:a20
	packh2	.s2	b4, b6, b12
||	packh2	.l2	b19, b9, b16
||	packl4	.l1	a9, a5, a8
	packl4	.l2	b25, b10, b9
||	packl4	.l1	a23, a18, a6
||	packh2	.s2	b5, b7, b10
||	bdec	.s1	.Lfl_k_fl_2, a29
	packl4	.l2	b22, b24, b8
||	packh2	.l1	a16, a18, a22
||	packh2	.s2	b18, b8, b25
	packh2	.l1	a17, a19, a7
||	stdw	.d1t2	b9:b8, *a2++[2]
||	packl4	.l2	b12, b10, b8
||	packh2	.s1	a20, a18, a11
	packl4	.l1	a22, a7, a7
||	packl4	.l2	b25, b16, b9
||	packh2	.s1	a21, a19, a21
	stdw	.d1t1	a7:a6, *-a2[1]
||	packl4	.l1	a11, a21, a9
||	stdw	.d2t2	b9:b8, *b26++[2]
	stdw	.d2t1	a9:a8, *-b26[1]
	b	.s2	.Ldone_k_fl_2
	nop	5

; k_fl_3: 70 instructions, 9 cycles per iteration (the units allow 9), 5 iterations overlap
;   k: ym yo yk cm co ck pa pb pc qa qb h0 h1 h2 h3
	.global	k_fl_3
	.section .text.k_fl_3,"ax",@progbits
	.align	5
k_fl_3:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-48, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	5, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	stw	.d2t1	a10, *+b15[3]
	stw	.d2t1	a11, *+b15[4]
	stw	.d2t1	a12, *+b15[5]
	stw	.d2t1	a13, *+b15[6]
	stw	.d2t1	a15, *+b15[7]
	stw	.d2t2	b3, *+b15[8]
	stw	.d2t2	b10, *+b15[9]
	stw	.d2t2	b11, *+b15[10]
	stw	.d2t2	b12, *+b15[11]
	stw	.d2t2	b13, *+b15[12]
	ldw	.d2t2	*+b1[0], b29
	ldw	.d1t1	*+a0[0], a25
||	ldw	.d2t2	*+b1[1], b31
	ldw	.d1t1	*+a0[1], a27
||	ldw	.d2t2	*+b1[3], b3
	ldw	.d1t1	*+a0[2], a29
||	ldw	.d2t2	*+b1[4], b26
	ldw	.d1t1	*+a0[5], a1
||	ldw	.d2t2	*+b1[5], b30
	ldw	.d1t1	*+a0[7], a26
||	ldw	.d2t2	*+b1[8], b27
	ldw	.d1t1	*+a0[9], a28
||	ldw	.d2t2	*+b1[10], b11
	ldw	.d1t1	*+a0[11], a24
||	ldw	.d2t2	*+b1[13], b28
	ldw	.d1t1	*+a0[12], a3
||	ldw	.d2t2	*+b1[6], b0
	ldw	.d1t1	*+a0[14], a31
||	ldw	.d2t2	*+b1[2], b1
||	[b0]	b	.s2	.Lflat_k_fl_3
	nop	4
	add	.l1x	-6, b2, a30
	nop	6
	ldndw	.d1t1	*a26++[1], a17:a16
||	nop
	ldndw	.d2t1	*b0++[1], a21:a20
	nop	1
	ldndw	.d2t2	*b27++[1], b21:b20
	nop	1
	mpyu4	.m2x	b29, a17, b5:b4
	add	.l1	a20, a17, a12
||	mpyu4	.m1	a20, a25, a17:a16
	nop	1
	add	.d1	a21, a16, a6
||	mpyu4	.m1	a16, a25, a19:a18
	ldndw	.d1t1	*a26++[1], a17:a16
||	mpyu4	.m2x	b29, a21, b19:b18
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a6, b21, a15
||	mpyu4	.m2	b20, b3, b21:b20
	add	.s1	a3, a15, a3
||	mpyu4	.m2	b21, b3, b23:b22
	ldndw	.d2t2	*b27++[1], b21:b20
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
	add	.s1	a31, a3, a31
||	add2	.d1	a16, a27, a13
	add	.s1x	a24, b10, a24
||	add2	.d2	b19, b31, b19
||	mpyu4	.m2x	b29, a17, b5:b4
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	add2	.d1	a19, a27, a0
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a6
||	mpyu4	.m1	a16, a25, a19:a18
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b17:b16
	ldndw	.d1t1	*a26++[1], a17:a16
||	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	mpy2	.m1	a15, a29, a5:a4
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a6, b21, a15
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	add2	.s2	b18, b31, b20
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a15, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b22, b24, b25
||	packh2	.l2	b23, b25, b21
	ldndw	.d2t2	*b27++[1], b21:b20
||	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packh2	.s2	b23, b17, b6
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b25, b21, b17
	add	.s1x	a24, b10, a24
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	mpyu4	.m2x	b29, a17, b5:b4
||	packh2	.s2	b22, b16, b7
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
||	packl4	.l2	b7, b6, b9
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a8, a22, a20
||	packh2	.l1	a9, a23, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a6
||	packh2	.s1	a18, a6, a10
||	packh2	.l2	b6, b24, b25
||	packh2	.s2	b7, b25, b23
||	mpyu4	.m1	a16, a25, a19:a18
||	packh2	.l1	a18, a4, a4
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b17:b16
	ldndw	.d1t1	*a26++[1], a17:a16
||	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	packl4	.l2	b25, b23, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a19, a5, a5
||	packh2	.s1	a9, a23, a9
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a6, b21, a15
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a19, a7, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a8, a22, a19
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a15, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b22, b24, b25
||	packh2	.l2	b23, b25, b21
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a19, a9, a9
.Lloop_k_fl_3:
	ldndw	.d2t2	*b27++[1], b21:b20
||	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packl4	.l1	a4, a5, a8
||	packh2	.l2x	b6, a6, b23
||	packh2	.s2	b23, b17, b6
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b25, b21, b17
||	packh2	.s2x	b7, a7, b7
||	stdw	.d2t1	a9:a8, *b11++[2]
	add	.s1x	a24, b10, a24
||	packl4	.l1	a20, a11, a9
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	mpyu4	.m2x	b29, a17, b5:b4
||	packl4	.l2	b23, b7, b8
||	packh2	.s2	b22, b16, b7
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
||	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b7, b6, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
||	bdec	.s1	.Lloop_k_fl_3, a30
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a8, a22, a20
||	packh2	.l1	a9, a23, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a6
||	packh2	.s1	a18, a6, a10
||	packh2	.l2	b6, b24, b25
||	packh2	.s2	b7, b25, b23
||	mpyu4	.m1	a16, a25, a19:a18
||	packh2	.l1	a18, a4, a4
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b17:b16
	ldndw	.d1t1	*a26++[1], a17:a16
||	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	packl4	.l2	b25, b23, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a19, a5, a5
||	packh2	.s1	a9, a23, a9
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a6, b21, a15
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a19, a7, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a8, a22, a19
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a15, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b22, b24, b25
||	packh2	.l2	b23, b25, b21
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a19, a9, a9
; epilog
	ldndw	.d2t2	*b27++[1], b21:b20
||	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packl4	.l1	a4, a5, a8
||	packh2	.l2x	b6, a6, b23
||	packh2	.s2	b23, b17, b6
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b25, b21, b17
||	packh2	.s2x	b7, a7, b7
||	stdw	.d2t1	a9:a8, *b11++[2]
	add	.s1x	a24, b10, a24
||	packl4	.l1	a20, a11, a9
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	mpyu4	.m2x	b29, a17, b5:b4
||	packl4	.l2	b23, b7, b8
||	packh2	.s2	b22, b16, b7
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
||	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b7, b6, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a8, a22, a20
||	packh2	.l1	a9, a23, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a6
||	packh2	.s1	a18, a6, a10
||	packh2	.l2	b6, b24, b25
||	packh2	.s2	b7, b25, b23
||	mpyu4	.m1	a16, a25, a19:a18
||	packh2	.l1	a18, a4, a4
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b17:b16
	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	packl4	.l2	b25, b23, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a19, a5, a5
||	packh2	.s1	a9, a23, a9
	add	.l2x	b20, a12, b10
||	add	.d1x	a6, b21, a15
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a19, a7, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a8, a22, a19
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a15, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b22, b24, b25
||	packh2	.l2	b23, b25, b21
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a19, a9, a9
	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packl4	.l1	a4, a5, a8
||	packh2	.l2x	b6, a6, b23
||	packh2	.s2	b23, b17, b6
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b25, b21, b17
||	packh2	.s2x	b7, a7, b7
||	stdw	.d2t1	a9:a8, *b11++[2]
	add	.s1x	a24, b10, a24
||	packl4	.l1	a20, a11, a9
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	packl4	.l2	b23, b7, b8
||	packh2	.s2	b22, b16, b7
	add2	.s2	b23, b26, b19
||	mpy2	.m2	b19, b1, b25:b24
||	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b7, b6, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a8, a22, a20
||	packh2	.l1	a9, a23, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	packh2	.s1	a18, a6, a10
||	packh2	.l2	b6, b24, b25
||	packh2	.s2	b7, b25, b23
||	packh2	.l1	a18, a4, a4
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b17:b16
	add2	.s2	b22, b26, b12
||	packl4	.l2	b25, b23, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a19, a5, a5
||	packh2	.s1	a9, a23, a9
	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a19, a7, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a8, a22, a19
	add	.d2x	b28, a24, b28
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b22, b24, b25
||	packh2	.l2	b23, b25, b21
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a19, a9, a9
	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	packl4	.l1	a4, a5, a8
||	packh2	.l2x	b6, a6, b23
||	packh2	.s2	b23, b17, b6
	mpy2	.m1x	a1, b8, a19:a18
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b25, b21, b17
||	packh2	.s2x	b7, a7, b7
||	stdw	.d2t1	a9:a8, *b11++[2]
	packl4	.l1	a20, a11, a9
||	mpy2	.m1	a0, a29, a23:a22
||	packl4	.l2	b23, b7, b8
||	packh2	.s2	b22, b16, b7
	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b7, b6, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
	packh2	.s1	a8, a22, a20
||	packh2	.l1	a9, a23, a11
||	mpy2	.m1x	a29, b13, a7:a6
	packh2	.s1	a18, a6, a10
||	packh2	.l2	b6, b24, b25
||	packh2	.s2	b7, b25, b23
||	packh2	.l1	a18, a4, a4
	packl4	.l2	b25, b23, b16
||	packh2	.l1	a19, a5, a5
||	packh2	.s1	a9, a23, a9
	packh2	.s1	a19, a7, a13
||	packh2	.l1	a8, a22, a19
	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a19, a9, a9
	packl4	.l1	a4, a5, a8
||	packh2	.l2x	b6, a6, b23
	packl4	.l1	a10, a13, a8
||	packh2	.s2x	b7, a7, b7
||	stdw	.d2t1	a9:a8, *b11++[2]
	packl4	.l1	a20, a11, a9
||	packl4	.l2	b23, b7, b8
	stdw	.d1t1	a9:a8, *a28++[2]
||	stdw	.d2t2	b9:b8, *-b11[1]
.Ldone_k_fl_3:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	stw	.d2t1	a24, *+b2[11]
	stw	.d2t1	a3, *+b2[12]
	stw	.d2t2	b28, *+b2[13]
	stw	.d2t1	a31, *+b2[14]
	ldw	.d2t1	*+b15[3], a10
	ldw	.d2t1	*+b15[4], a11
	ldw	.d2t1	*+b15[5], a12
	ldw	.d2t1	*+b15[6], a13
	ldw	.d2t1	*+b15[7], a15
	ldw	.d2t2	*+b15[8], b3
	ldw	.d2t2	*+b15[9], b10
	ldw	.d2t2	*+b15[10], b11
	ldw	.d2t2	*+b15[11], b12
	ldw	.d2t2	*+b15[12], b13
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	48, b15
	nop	1
.Lflat_k_fl_3:		; n < 5
	add	.l1x	-2, b2, a30
.Lfl_k_fl_3:
	nop	6
	ldndw	.d1t1	*a26++[1], a17:a16
	ldndw	.d2t1	*b0++[1], a21:a20
	nop	1
	ldndw	.d2t2	*b27++[1], b21:b20
	nop	1
	mpyu4	.m2x	b29, a17, b5:b4
	add	.l1	a20, a17, a12
||	mpyu4	.m1	a20, a25, a17:a16
	nop	1
	add	.d1	a21, a16, a6
||	mpyu4	.m1	a16, a25, a19:a18
	mpyu4	.m2x	b29, a21, b19:b18
	add	.l2x	b20, a12, b10
||	add	.d1x	a6, b21, a15
||	mpyu4	.m2	b20, b3, b21:b20
	add	.s1	a3, a15, a3
||	mpyu4	.m2	b21, b3, b23:b22
	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
	add	.s1	a31, a3, a31
||	add2	.d1	a16, a27, a13
	add	.s1x	a24, b10, a24
||	add2	.d2	b19, b31, b19
	add2	.s2	b23, b26, b19
||	mpy2	.m2	b19, b1, b25:b24
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	add2	.d1	a19, a27, a0
||	add2	.l2	b5, b31, b5
	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b17:b16
	add2	.s2	b22, b26, b12
||	mpy2	.m1	a15, a29, a5:a4
	mpy2	.m1	a13, a29, a7:a6
||	add2	.s2	b18, b31, b20
	add	.d2x	b28, a24, b28
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b22, b24, b25
||	packh2	.l2	b23, b25, b21
	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	packh2	.s2	b23, b17, b6
	mpy2	.m1x	a1, b8, a19:a18
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b25, b21, b17
	mpy2	.m1	a0, a29, a23:a22
||	packh2	.s2	b22, b16, b7
	packl4	.l2	b7, b6, b9
	packh2	.s1	a8, a22, a20
||	packh2	.l1	a9, a23, a11
||	mpy2	.m1x	a29, b13, a7:a6
	packh2	.s1	a18, a6, a10
||	packh2	.l2	b6, b24, b25
||	packh2	.s2	b7, b25, b23
||	packh2	.l1	a18, a4, a4
	packl4	.l2	b25, b23, b16
||	packh2	.l1	a19, a5, a5
||	packh2	.s1	a9, a23, a9
	packh2	.s1	a19, a7, a13
||	packh2	.l1	a8, a22, a19
	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a19, a9, a9
||	bdec	.s1	.Lfl_k_fl_3, a30
	packl4	.l1	a4, a5, a8
||	packh2	.l2x	b6, a6, b23
	packl4	.l1	a10, a13, a8
||	packh2	.s2x	b7, a7, b7
||	stdw	.d2t1	a9:a8, *b11++[2]
	packl4	.l1	a20, a11, a9
||	packl4	.l2	b23, b7, b8
	stdw	.d1t1	a9:a8, *a28++[2]
||	stdw	.d2t2	b9:b8, *-b11[1]
	nop	1
	b	.s2	.Ldone_k_fl_3
	nop	5

; k_fl_0s: 70 instructions, 9 cycles per iteration (the units allow 9), 4 iterations overlap
;   k: ym yo yk cm co ck pa pb pc qa qb h0 h1 h2 h3
	.global	k_fl_0s
	.section .text.k_fl_0s,"ax",@progbits
	.align	5
k_fl_0s:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-32, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	4, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	stw	.d2t1	a11, *+b15[3]
	stw	.d2t2	b3, *+b15[4]
	stw	.d2t2	b10, *+b15[5]
	stw	.d2t2	b11, *+b15[6]
	stw	.d2t2	b12, *+b15[7]
	stw	.d2t2	b13, *+b15[8]
	ldw	.d1t1	*+a0[0], a24
||	ldw	.d2t2	*+b1[0], b29
	ldw	.d1t1	*+a0[1], a28
||	ldw	.d2t2	*+b1[1], b31
	ldw	.d1t1	*+a0[2], a26
||	ldw	.d2t2	*+b1[3], b3
	ldw	.d1t1	*+a0[3], a30
||	ldw	.d2t2	*+b1[5], b28
	ldw	.d1t1	*+a0[4], a25
||	ldw	.d2t2	*+b1[7], b13
	ldw	.d1t1	*+a0[5], a1
||	ldw	.d2t2	*+b1[10], b26
	ldw	.d1t1	*+a0[6], a27
||	ldw	.d2t2	*+b1[11], b11
	ldw	.d1t1	*+a0[8], a31
||	ldw	.d2t2	*+b1[14], b27
	ldw	.d1t1	*+a0[9], a2
||	ldw	.d2t2	*+b1[2], b0
	ldw	.d1t1	*+a0[13], a3
||	ldw	.d2t2	*+b1[12], b1
||	[b0]	b	.s2	.Lflat_k_fl_0s
	nop	4
	add	.l1x	-5, b2, a29
	nop	3
	ldndw	.d2t1	*b13++[1], a7:a6
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
	nop	1
	ldndw	.d1t2	*a27++[1], b17:b16
	nop	2
	ldndw	.d1t2	*a31++[1], b23:b22
	nop	1
	add	.d2x	b16, a7, b18
||	mpyu4	.m2	b16, b29, b19:b18
	add	.d2x	b17, a6, b17
||	mpyu4	.m1x	a24, b17, a19:a18
||	mpyu4	.m2x	b29, a6, b25:b24
	ldndw	.d2t1	*b13++[1], a7:a6
||	mpyu4	.m1	a7, a24, a21:a20
	add	.d2	b18, b22, b17
||	add	.s2	b17, b23, b9
	ldndw	.d1t2	*a27++[1], b17:b16
||	add	.s2	b11, b17, b11
||	add	.d2	b1, b9, b1
||	mpyu4	.m1x	a30, b22, a23:a22
	add2	.l2	b19, b31, b19
||	add2	.s1	a18, a28, a7
||	add2	.s2	b24, b31, b22
	add	.s2	b27, b1, b27
||	mpyu4	.m2	b23, b3, b21:b20
||	mpy2	.m1	a7, a26, a5:a4
||	add2	.l2	b25, b31, b30
||	add2	.s1	a20, a28, a20
	ldndw	.d1t2	*a31++[1], b23:b22
||	add2	.d2	b18, b31, b23
||	mpy2	.m2	b22, b0, b5:b4
	add2	.d1	a23, a25, a11
||	mpy2	.m2	b19, b0, b7:b6
	add	.d2x	b16, a7, b18
||	add	.d1x	a3, b11, a3
||	mpyu4	.m2	b16, b29, b19:b18
||	add2	.s1	a19, a28, a9
||	mpy2	.m1	a20, a26, a17:a16
	add	.d2x	b17, a6, b17
||	add2	.d1	a22, a25, a23
||	mpyu4	.m1x	a24, b17, a19:a18
||	mpyu4	.m2x	b29, a6, b25:b24
||	add2	.s1	a21, a28, a0
	ldndw	.d2t1	*b13++[1], a7:a6
||	add2	.d1x	a25, b20, a17
||	mpy2	.m2	b23, b0, b17:b16
||	mpyu4	.m1	a7, a24, a21:a20
	add	.d2	b18, b22, b17
||	add	.s2	b17, b23, b9
||	mpy2	.m2x	b28, a11, b9:b8
||	mpy2	.m1	a17, a1, a9:a8
	ldndw	.d1t2	*a27++[1], b17:b16
||	add	.s2	b11, b17, b11
||	add	.d2	b1, b9, b1
||	mpyu4	.m1x	a30, b22, a23:a22
||	mpy2	.m2x	b28, a23, b7:b6
	add2	.l2	b19, b31, b19
||	add2	.s1	a18, a28, a7
||	mpy2	.m1	a9, a26, a17:a16
||	add2	.s2	b24, b31, b22
||	mpy2	.m2	b30, b0, b19:b18
	add	.s2	b27, b1, b27
||	mpyu4	.m2	b23, b3, b21:b20
||	add2	.l1x	a25, b21, a23
||	mpy2	.m1	a7, a26, a5:a4
||	add2	.l2	b25, b31, b30
||	add2	.s1	a20, a28, a20
	ldndw	.d1t2	*a31++[1], b23:b22
||	mpy2	.m1	a23, a1, a19:a18
||	add2	.d2	b18, b31, b23
||	packh2	.s2	b7, b8, b25
||	packh2	.l2	b6, b9, b10
||	packh2	.l1	a4, a9, a18
||	mpy2	.m2	b22, b0, b5:b4
||	packh2	.s1	a16, a9, a9
.Lloop_k_fl_0s:
	add2	.d1	a23, a25, a11
||	packh2	.l2	b17, b6, b22
||	packh2	.s2	b16, b7, b24
||	mpy2	.m2	b19, b0, b7:b6
||	packh2	.l1	a5, a8, a23
||	packh2	.s1	a17, a8, a5
||	mpy2	.m1	a0, a26, a21:a20
	add	.d2x	b16, a7, b18
||	add	.d1x	a3, b11, a3
||	mpyu4	.m2	b16, b29, b19:b18
||	add2	.s1	a19, a28, a9
||	packh2	.s2	b5, b6, b12
||	packh2	.l2	b18, b9, b16
||	mpy2	.m1	a20, a26, a17:a16
||	packl4	.l1	a5, a9, a8
	add	.d2x	b17, a6, b17
||	add2	.d1	a22, a25, a23
||	packl4	.l2	b25, b10, b9
||	mpyu4	.m1x	a24, b17, a19:a18
||	packl4	.l1	a23, a18, a6
||	mpyu4	.m2x	b29, a6, b25:b24
||	packh2	.s2	b4, b7, b10
||	add2	.s1	a21, a28, a0
	ldndw	.d2t1	*b13++[1], a7:a6
||	add2	.d1x	a25, b20, a17
||	mpy2	.m2	b23, b0, b17:b16
||	packl4	.l2	b22, b24, b8
||	packh2	.l1	a17, a18, a7
||	packh2	.s2	b19, b8, b25
||	mpyu4	.m1	a7, a24, a21:a20
||	bdec	.s1	.Lloop_k_fl_0s, a29
	add	.d2	b18, b22, b17
||	add	.s2	b17, b23, b9
||	mpy2	.m2x	b28, a11, b9:b8
||	mpy2	.m1	a17, a1, a9:a8
||	packh2	.l1	a16, a19, a11
||	stdw	.d1t2	b9:b8, *a2++[2]
||	packl4	.l2	b12, b10, b8
||	packh2	.s1	a21, a18, a21
	ldndw	.d1t2	*a27++[1], b17:b16
||	add	.s2	b11, b17, b11
||	add	.d2	b1, b9, b1
||	mpyu4	.m1x	a30, b22, a23:a22
||	mpy2	.m2x	b28, a23, b7:b6
||	packl4	.l1	a7, a11, a7
||	packl4	.l2	b25, b16, b9
||	packh2	.s1	a20, a19, a23
	add2	.l2	b19, b31, b19
||	add2	.s1	a18, a28, a7
||	mpy2	.m1	a9, a26, a17:a16
||	stdw	.d1t1	a7:a6, *-a2[1]
||	add2	.s2	b24, b31, b22
||	mpy2	.m2	b30, b0, b19:b18
||	packl4	.l1	a21, a23, a9
||	stdw	.d2t2	b9:b8, *b26++[2]
	add	.s2	b27, b1, b27
||	mpyu4	.m2	b23, b3, b21:b20
||	add2	.l1x	a25, b21, a23
||	mpy2	.m1	a7, a26, a5:a4
||	add2	.l2	b25, b31, b30
||	add2	.s1	a20, a28, a20
||	stdw	.d2t1	a9:a8, *-b26[1]
	ldndw	.d1t2	*a31++[1], b23:b22
||	mpy2	.m1	a23, a1, a19:a18
||	add2	.d2	b18, b31, b23
||	packh2	.s2	b7, b8, b25
||	packh2	.l2	b6, b9, b10
||	packh2	.l1	a4, a9, a18
||	mpy2	.m2	b22, b0, b5:b4
||	packh2	.s1	a16, a9, a9
; epilog
	add2	.d1	a23, a25, a11
||	packh2	.l2	b17, b6, b22
||	packh2	.s2	b16, b7, b24
||	mpy2	.m2	b19, b0, b7:b6
||	packh2	.l1	a5, a8, a23
||	packh2	.s1	a17, a8, a5
||	mpy2	.m1	a0, a26, a21:a20
	add	.d2x	b16, a7, b18
||	add	.d1x	a3, b11, a3
||	mpyu4	.m2	b16, b29, b19:b18
||	add2	.s1	a19, a28, a9
||	packh2	.s2	b5, b6, b12
||	packh2	.l2	b18, b9, b16
||	mpy2	.m1	a20, a26, a17:a16
||	packl4	.l1	a5, a9, a8
	add	.d2x	b17, a6, b17
||	add2	.d1	a22, a25, a23
||	packl4	.l2	b25, b10, b9
||	mpyu4	.m1x	a24, b17, a19:a18
||	packl4	.l1	a23, a18, a6
||	mpyu4	.m2x	b29, a6, b25:b24
||	packh2	.s2	b4, b7, b10
||	add2	.s1	a21, a28, a0
	add2	.d1x	a25, b20, a17
||	mpy2	.m2	b23, b0, b17:b16
||	packl4	.l2	b22, b24, b8
||	packh2	.l1	a17, a18, a7
||	packh2	.s2	b19, b8, b25
||	mpyu4	.m1	a7, a24, a21:a20
	add	.d2	b18, b22, b17
||	add	.s2	b17, b23, b9
||	mpy2	.m2x	b28, a11, b9:b8
||	mpy2	.m1	a17, a1, a9:a8
||	packh2	.l1	a16, a19, a11
||	stdw	.d1t2	b9:b8, *a2++[2]
||	packl4	.l2	b12, b10, b8
||	packh2	.s1	a21, a18, a21
	add	.s2	b11, b17, b11
||	add	.d2	b1, b9, b1
||	mpyu4	.m1x	a30, b22, a23:a22
||	mpy2	.m2x	b28, a23, b7:b6
||	packl4	.l1	a7, a11, a7
||	packl4	.l2	b25, b16, b9
||	packh2	.s1	a20, a19, a23
	add2	.l2	b19, b31, b19
||	add2	.s1	a18, a28, a7
||	mpy2	.m1	a9, a26, a17:a16
||	stdw	.d1t1	a7:a6, *-a2[1]
||	add2	.s2	b24, b31, b22
||	mpy2	.m2	b30, b0, b19:b18
||	packl4	.l1	a21, a23, a9
||	stdw	.d2t2	b9:b8, *b26++[2]
	add	.s2	b27, b1, b27
||	mpyu4	.m2	b23, b3, b21:b20
||	add2	.l1x	a25, b21, a23
||	mpy2	.m1	a7, a26, a5:a4
||	add2	.l2	b25, b31, b30
||	add2	.s1	a20, a28, a20
||	stdw	.d2t1	a9:a8, *-b26[1]
	mpy2	.m1	a23, a1, a19:a18
||	add2	.d2	b18, b31, b23
||	packh2	.s2	b7, b8, b25
||	packh2	.l2	b6, b9, b10
||	packh2	.l1	a4, a9, a18
||	mpy2	.m2	b22, b0, b5:b4
||	packh2	.s1	a16, a9, a9
	add2	.d1	a23, a25, a11
||	packh2	.l2	b17, b6, b22
||	packh2	.s2	b16, b7, b24
||	mpy2	.m2	b19, b0, b7:b6
||	packh2	.l1	a5, a8, a23
||	packh2	.s1	a17, a8, a5
||	mpy2	.m1	a0, a26, a21:a20
	add	.d1x	a3, b11, a3
||	add2	.s1	a19, a28, a9
||	packh2	.s2	b5, b6, b12
||	packh2	.l2	b18, b9, b16
||	mpy2	.m1	a20, a26, a17:a16
||	packl4	.l1	a5, a9, a8
	add2	.d1	a22, a25, a23
||	packl4	.l2	b25, b10, b9
||	packl4	.l1	a23, a18, a6
||	packh2	.s2	b4, b7, b10
||	add2	.s1	a21, a28, a0
	add2	.d1x	a25, b20, a17
||	mpy2	.m2	b23, b0, b17:b16
||	packl4	.l2	b22, b24, b8
||	packh2	.l1	a17, a18, a7
||	packh2	.s2	b19, b8, b25
	mpy2	.m2x	b28, a11, b9:b8
||	mpy2	.m1	a17, a1, a9:a8
||	packh2	.l1	a16, a19, a11
||	stdw	.d1t2	b9:b8, *a2++[2]
||	packl4	.l2	b12, b10, b8
||	packh2	.s1	a21, a18, a21
	mpy2	.m2x	b28, a23, b7:b6
||	packl4	.l1	a7, a11, a7
||	packl4	.l2	b25, b16, b9
||	packh2	.s1	a20, a19, a23
	mpy2	.m1	a9, a26, a17:a16
||	stdw	.d1t1	a7:a6, *-a2[1]
||	mpy2	.m2	b30, b0, b19:b18
||	packl4	.l1	a21, a23, a9
||	stdw	.d2t2	b9:b8, *b26++[2]
	add2	.l1x	a25, b21, a23
||	stdw	.d2t1	a9:a8, *-b26[1]
	mpy2	.m1	a23, a1, a19:a18
||	packh2	.s2	b7, b8, b25
||	packh2	.l2	b6, b9, b10
||	packh2	.l1	a4, a9, a18
||	packh2	.s1	a16, a9, a9
	packh2	.l2	b17, b6, b22
||	packh2	.s2	b16, b7, b24
||	packh2	.l1	a5, a8, a23
||	packh2	.s1	a17, a8, a5
||	mpy2	.m1	a0, a26, a21:a20
	packh2	.s2	b5, b6, b12
||	packh2	.l2	b18, b9, b16
||	packl4	.l1	a5, a9, a8
	packl4	.l2	b25, b10, b9
||	packl4	.l1	a23, a18, a6
||	packh2	.s2	b4, b7, b10
	packl4	.l2	b22, b24, b8
||	packh2	.l1	a17, a18, a7
||	packh2	.s2	b19, b8, b25
	packh2	.l1	a16, a19, a11
||	stdw	.d1t2	b9:b8, *a2++[2]
||	packl4	.l2	b12, b10, b8
||	packh2	.s1	a21, a18, a21
	packl4	.l1	a7, a11, a7
||	packl4	.l2	b25, b16, b9
||	packh2	.s1	a20, a19, a23
	stdw	.d1t1	a7:a6, *-a2[1]
||	packl4	.l1	a21, a23, a9
||	stdw	.d2t2	b9:b8, *b26++[2]
	stdw	.d2t1	a9:a8, *-b26[1]
.Ldone_k_fl_0s:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	stw	.d2t2	b11, *+b2[11]
	stw	.d2t2	b1, *+b2[12]
	stw	.d2t1	a3, *+b2[13]
	stw	.d2t2	b27, *+b2[14]
	ldw	.d2t1	*+b15[3], a11
	ldw	.d2t2	*+b15[4], b3
	ldw	.d2t2	*+b15[5], b10
	ldw	.d2t2	*+b15[6], b11
	ldw	.d2t2	*+b15[7], b12
	ldw	.d2t2	*+b15[8], b13
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	32, b15
	nop	1
.Lflat_k_fl_0s:		; n < 4
	add	.l1x	-2, b2, a29
.Lfl_k_fl_0s:
	nop	3
	ldndw	.d2t1	*b13++[1], a7:a6
	nop	1
	ldndw	.d1t2	*a27++[1], b17:b16
	nop	2
	ldndw	.d1t2	*a31++[1], b23:b22
	nop	1
	add	.d2x	b16, a7, b18
||	mpyu4	.m2	b16, b29, b19:b18
	add	.d2x	b17, a6, b17
||	mpyu4	.m1x	a24, b17, a19:a18
||	mpyu4	.m2x	b29, a6, b25:b24
	mpyu4	.m1	a7, a24, a21:a20
	add	.d2	b18, b22, b17
||	add	.s2	b17, b23, b9
	add	.s2	b11, b17, b11
||	add	.d2	b1, b9, b1
||	mpyu4	.m1x	a30, b22, a23:a22
	add2	.l2	b19, b31, b19
||	add2	.s1	a18, a28, a7
||	add2	.s2	b24, b31, b22
	add	.s2	b27, b1, b27
||	mpyu4	.m2	b23, b3, b21:b20
||	mpy2	.m1	a7, a26, a5:a4
||	add2	.l2	b25, b31, b30
||	add2	.s1	a20, a28, a20
	add2	.d2	b18, b31, b23
||	mpy2	.m2	b22, b0, b5:b4
	add2	.d1	a23, a25, a11
||	mpy2	.m2	b19, b0, b7:b6
	add	.d1x	a3, b11, a3
||	add2	.s1	a19, a28, a9
||	mpy2	.m1	a20, a26, a17:a16
	add2	.d1	a22, a25, a23
||	add2	.s1	a21, a28, a0
	add2	.d1x	a25, b20, a17
||	mpy2	.m2	b23, b0, b17:b16
	mpy2	.m2x	b28, a11, b9:b8
||	mpy2	.m1	a17, a1, a9:a8
	mpy2	.m2x	b28, a23, b7:b6
	mpy2	.m1	a9, a26, a17:a16
||	mpy2	.m2	b30, b0, b19:b18
	add2	.l1x	a25, b21, a23
	mpy2	.m1	a23, a1, a19:a18
||	packh2	.s2	b7, b8, b25
||	packh2	.l2	b6, b9, b10
||	packh2	.l1	a4, a9, a18
||	packh2	.s1	a16, a9, a9
	packh2	.l2	b17, b6, b22
||	packh2	.s2	b16, b7, b24
||	packh2	.l1	a5, a8, a23
||	packh2	.s1	a17, a8, a5
||	mpy2	.m1	a0, a26, a21:a20
	packh2	.s2	b5, b6, b12
||	packh2	.l2	b18, b9, b16
||	packl4	.l1	a5, a9, a8
	packl4	.l2	b25, b10, b9
||	packl4	.l1	a23, a18, a6
||	packh2	.s2	b4, b7, b10
||	bdec	.s1	.Lfl_k_fl_0s, a29
	packl4	.l2	b22, b24, b8
||	packh2	.l1	a17, a18, a7
||	packh2	.s2	b19, b8, b25
	packh2	.l1	a16, a19, a11
||	stdw	.d1t2	b9:b8, *a2++[2]
||	packl4	.l2	b12, b10, b8
||	packh2	.s1	a21, a18, a21
	packl4	.l1	a7, a11, a7
||	packl4	.l2	b25, b16, b9
||	packh2	.s1	a20, a19, a23
	stdw	.d1t1	a7:a6, *-a2[1]
||	packl4	.l1	a21, a23, a9
||	stdw	.d2t2	b9:b8, *b26++[2]
	stdw	.d2t1	a9:a8, *-b26[1]
	b	.s2	.Ldone_k_fl_0s
	nop	5

; k_fl_1s: 70 instructions, 9 cycles per iteration (the units allow 9), 5 iterations overlap
;   k: ym yo yk cm co ck pa pb pc qa qb h0 h1 h2 h3
	.global	k_fl_1s
	.section .text.k_fl_1s,"ax",@progbits
	.align	5
k_fl_1s:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-48, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	5, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	stw	.d2t1	a10, *+b15[3]
	stw	.d2t1	a11, *+b15[4]
	stw	.d2t1	a12, *+b15[5]
	stw	.d2t1	a13, *+b15[6]
	stw	.d2t1	a15, *+b15[7]
	stw	.d2t2	b3, *+b15[8]
	stw	.d2t2	b10, *+b15[9]
	stw	.d2t2	b11, *+b15[10]
	stw	.d2t2	b12, *+b15[11]
	stw	.d2t2	b13, *+b15[12]
	ldw	.d2t2	*+b1[0], b29
	ldw	.d1t1	*+a0[0], a25
||	ldw	.d2t2	*+b1[1], b31
	ldw	.d1t1	*+a0[1], a27
||	ldw	.d2t2	*+b1[3], b3
	ldw	.d1t1	*+a0[2], a29
||	ldw	.d2t2	*+b1[4], b26
	ldw	.d1t1	*+a0[5], a1
||	ldw	.d2t2	*+b1[5], b30
	ldw	.d1t1	*+a0[7], a26
||	ldw	.d2t2	*+b1[8], b27
	ldw	.d1t1	*+a0[9], a28
||	ldw	.d2t2	*+b1[10], b11
	ldw	.d1t1	*+a0[11], a24
||	ldw	.d2t2	*+b1[13], b28
	ldw	.d1t1	*+a0[12], a3
||	ldw	.d2t2	*+b1[6], b0
	ldw	.d1t1	*+a0[14], a31
||	ldw	.d2t2	*+b1[2], b1
||	[b0]	b	.s2	.Lflat_k_fl_1s
	nop	4
	add	.l1x	-6, b2, a30
	nop	6
	ldndw	.d1t1	*a26++[1], a17:a16
||	nop
	ldndw	.d2t1	*b0++[1], a21:a20
	nop	1
	ldndw	.d2t2	*b27++[1], b21:b20
	nop	1
	mpyu4	.m2x	b29, a17, b5:b4
	add	.l1	a20, a17, a12
||	mpyu4	.m1	a20, a25, a17:a16
	nop	1
	add	.d1	a21, a16, a7
||	mpyu4	.m1	a16, a25, a19:a18
	ldndw	.d1t1	*a26++[1], a17:a16
||	mpyu4	.m2x	b29, a21, b19:b18
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a7, b21, a8
||	mpyu4	.m2	b20, b3, b21:b20
	add	.s1	a3, a8, a3
||	mpyu4	.m2	b21, b3, b23:b22
	ldndw	.d2t2	*b27++[1], b21:b20
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
	add	.s1	a31, a3, a31
||	add2	.d1	a16, a27, a13
	add	.s1x	a24, b10, a24
||	add2	.d2	b19, b31, b19
||	mpyu4	.m2x	b29, a17, b5:b4
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	add2	.d1	a19, a27, a0
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a7
||	mpyu4	.m1	a16, a25, a19:a18
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b25:b24
	ldndw	.d1t1	*a26++[1], a17:a16
||	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	mpy2	.m1	a15, a29, a5:a4
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a7, b21, a8
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	add2	.s2	b18, b31, b20
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a8, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b22, b25, b21
||	packh2	.l2	b23, b24, b17
	ldndw	.d2t2	*b27++[1], b21:b20
||	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packh2	.s2	b23, b24, b6
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b21, b17, b17
	add	.s1x	a24, b10, a24
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	mpyu4	.m2x	b29, a17, b5:b4
||	packh2	.s2	b22, b25, b7
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
||	packl4	.l2	b7, b6, b9
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a8, a23, a20
||	packh2	.l1	a9, a22, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a7
||	packh2	.s1	a18, a7, a10
||	packh2	.l2	b6, b25, b23
||	packh2	.s2	b7, b24, b25
||	mpyu4	.m1	a16, a25, a19:a18
||	packh2	.l1	a18, a5, a5
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b25:b24
	ldndw	.d1t1	*a26++[1], a17:a16
||	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	packl4	.l2	b23, b25, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a19, a4, a15
||	packh2	.s1	a9, a22, a9
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a7, b21, a8
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a19, a6, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a8, a23, a19
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a8, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b22, b25, b21
||	packh2	.l2	b23, b24, b17
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a19, a9, a9
.Lloop_k_fl_1s:
	ldndw	.d2t2	*b27++[1], b21:b20
||	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packl4	.l1	a5, a15, a8
||	packh2	.l2x	b6, a7, b23
||	packh2	.s2	b23, b24, b6
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b21, b17, b17
||	packh2	.s2x	b7, a6, b7
||	stdw	.d2t1	a9:a8, *b11++[2]
	add	.s1x	a24, b10, a24
||	packl4	.l1	a20, a11, a9
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	mpyu4	.m2x	b29, a17, b5:b4
||	packl4	.l2	b23, b7, b8
||	packh2	.s2	b22, b25, b7
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
||	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b7, b6, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
||	bdec	.s1	.Lloop_k_fl_1s, a30
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a8, a23, a20
||	packh2	.l1	a9, a22, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a7
||	packh2	.s1	a18, a7, a10
||	packh2	.l2	b6, b25, b23
||	packh2	.s2	b7, b24, b25
||	mpyu4	.m1	a16, a25, a19:a18
||	packh2	.l1	a18, a5, a5
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b25:b24
	ldndw	.d1t1	*a26++[1], a17:a16
||	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	packl4	.l2	b23, b25, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a19, a4, a15
||	packh2	.s1	a9, a22, a9
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a7, b21, a8
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a19, a6, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a8, a23, a19
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a8, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b22, b25, b21
||	packh2	.l2	b23, b24, b17
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a19, a9, a9
; epilog
	ldndw	.d2t2	*b27++[1], b21:b20
||	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packl4	.l1	a5, a15, a8
||	packh2	.l2x	b6, a7, b23
||	packh2	.s2	b23, b24, b6
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b21, b17, b17
||	packh2	.s2x	b7, a6, b7
||	stdw	.d2t1	a9:a8, *b11++[2]
	add	.s1x	a24, b10, a24
||	packl4	.l1	a20, a11, a9
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	mpyu4	.m2x	b29, a17, b5:b4
||	packl4	.l2	b23, b7, b8
||	packh2	.s2	b22, b25, b7
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
||	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b7, b6, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a8, a23, a20
||	packh2	.l1	a9, a22, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a7
||	packh2	.s1	a18, a7, a10
||	packh2	.l2	b6, b25, b23
||	packh2	.s2	b7, b24, b25
||	mpyu4	.m1	a16, a25, a19:a18
||	packh2	.l1	a18, a5, a5
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b25:b24
	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	packl4	.l2	b23, b25, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a19, a4, a15
||	packh2	.s1	a9, a22, a9
	add	.l2x	b20, a12, b10
||	add	.d1x	a7, b21, a8
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a19, a6, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a8, a23, a19
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a8, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b22, b25, b21
||	packh2	.l2	b23, b24, b17
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a19, a9, a9
	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packl4	.l1	a5, a15, a8
||	packh2	.l2x	b6, a7, b23
||	packh2	.s2	b23, b24, b6
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b21, b17, b17
||	packh2	.s2x	b7, a6, b7
||	stdw	.d2t1	a9:a8, *b11++[2]
	add	.s1x	a24, b10, a24
||	packl4	.l1	a20, a11, a9
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	packl4	.l2	b23, b7, b8
||	packh2	.s2	b22, b25, b7
	add2	.s2	b23, b26, b19
||	mpy2	.m2	b19, b1, b25:b24
||	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b7, b6, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a8, a23, a20
||	packh2	.l1	a9, a22, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	packh2	.s1	a18, a7, a10
||	packh2	.l2	b6, b25, b23
||	packh2	.s2	b7, b24, b25
||	packh2	.l1	a18, a5, a5
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b25:b24
	add2	.s2	b22, b26, b12
||	packl4	.l2	b23, b25, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a19, a4, a15
||	packh2	.s1	a9, a22, a9
	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a19, a6, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a8, a23, a19
	add	.d2x	b28, a24, b28
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b22, b25, b21
||	packh2	.l2	b23, b24, b17
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a19, a9, a9
	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	packl4	.l1	a5, a15, a8
||	packh2	.l2x	b6, a7, b23
||	packh2	.s2	b23, b24, b6
	mpy2	.m1x	a1, b8, a19:a18
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b21, b17, b17
||	packh2	.s2x	b7, a6, b7
||	stdw	.d2t1	a9:a8, *b11++[2]
	packl4	.l1	a20, a11, a9
||	mpy2	.m1	a0, a29, a23:a22
||	packl4	.l2	b23, b7, b8
||	packh2	.s2	b22, b25, b7
	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b7, b6, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
	packh2	.s1	a8, a23, a20
||	packh2	.l1	a9, a22, a11
||	mpy2	.m1x	a29, b13, a7:a6
	packh2	.s1	a18, a7, a10
||	packh2	.l2	b6, b25, b23
||	packh2	.s2	b7, b24, b25
||	packh2	.l1	a18, a5, a5
	packl4	.l2	b23, b25, b16
||	packh2	.l1	a19, a4, a15
||	packh2	.s1	a9, a22, a9
	packh2	.s1	a19, a6, a13
||	packh2	.l1	a8, a23, a19
	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a19, a9, a9
	packl4	.l1	a5, a15, a8
||	packh2	.l2x	b6, a7, b23
	packl4	.l1	a10, a13, a8
||	packh2	.s2x	b7, a6, b7
||	stdw	.d2t1	a9:a8, *b11++[2]
	packl4	.l1	a20, a11, a9
||	packl4	.l2	b23, b7, b8
	stdw	.d1t1	a9:a8, *a28++[2]
||	stdw	.d2t2	b9:b8, *-b11[1]
.Ldone_k_fl_1s:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	stw	.d2t1	a24, *+b2[11]
	stw	.d2t1	a3, *+b2[12]
	stw	.d2t2	b28, *+b2[13]
	stw	.d2t1	a31, *+b2[14]
	ldw	.d2t1	*+b15[3], a10
	ldw	.d2t1	*+b15[4], a11
	ldw	.d2t1	*+b15[5], a12
	ldw	.d2t1	*+b15[6], a13
	ldw	.d2t1	*+b15[7], a15
	ldw	.d2t2	*+b15[8], b3
	ldw	.d2t2	*+b15[9], b10
	ldw	.d2t2	*+b15[10], b11
	ldw	.d2t2	*+b15[11], b12
	ldw	.d2t2	*+b15[12], b13
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	48, b15
	nop	1
.Lflat_k_fl_1s:		; n < 5
	add	.l1x	-2, b2, a30
.Lfl_k_fl_1s:
	nop	6
	ldndw	.d1t1	*a26++[1], a17:a16
	ldndw	.d2t1	*b0++[1], a21:a20
	nop	1
	ldndw	.d2t2	*b27++[1], b21:b20
	nop	1
	mpyu4	.m2x	b29, a17, b5:b4
	add	.l1	a20, a17, a12
||	mpyu4	.m1	a20, a25, a17:a16
	nop	1
	add	.d1	a21, a16, a7
||	mpyu4	.m1	a16, a25, a19:a18
	mpyu4	.m2x	b29, a21, b19:b18
	add	.l2x	b20, a12, b10
||	add	.d1x	a7, b21, a8
||	mpyu4	.m2	b20, b3, b21:b20
	add	.s1	a3, a8, a3
||	mpyu4	.m2	b21, b3, b23:b22
	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
	add	.s1	a31, a3, a31
||	add2	.d1	a16, a27, a13
	add	.s1x	a24, b10, a24
||	add2	.d2	b19, b31, b19
	add2	.s2	b23, b26, b19
||	mpy2	.m2	b19, b1, b25:b24
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	add2	.d1	a19, a27, a0
||	add2	.l2	b5, b31, b5
	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b25:b24
	add2	.s2	b22, b26, b12
||	mpy2	.m1	a15, a29, a5:a4
	mpy2	.m1	a13, a29, a7:a6
||	add2	.s2	b18, b31, b20
	add	.d2x	b28, a24, b28
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b22, b25, b21
||	packh2	.l2	b23, b24, b17
	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	packh2	.s2	b23, b24, b6
	mpy2	.m1x	a1, b8, a19:a18
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b21, b17, b17
	mpy2	.m1	a0, a29, a23:a22
||	packh2	.s2	b22, b25, b7
	packl4	.l2	b7, b6, b9
	packh2	.s1	a8, a23, a20
||	packh2	.l1	a9, a22, a11
||	mpy2	.m1x	a29, b13, a7:a6
	packh2	.s1	a18, a7, a10
||	packh2	.l2	b6, b25, b23
||	packh2	.s2	b7, b24, b25
||	packh2	.l1	a18, a5, a5
	packl4	.l2	b23, b25, b16
||	packh2	.l1	a19, a4, a15
||	packh2	.s1	a9, a22, a9
	packh2	.s1	a19, a6, a13
||	packh2	.l1	a8, a23, a19
	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a19, a9, a9
||	bdec	.s1	.Lfl_k_fl_1s, a30
	packl4	.l1	a5, a15, a8
||	packh2	.l2x	b6, a7, b23
	packl4	.l1	a10, a13, a8
||	packh2	.s2x	b7, a6, b7
||	stdw	.d2t1	a9:a8, *b11++[2]
	packl4	.l1	a20, a11, a9
||	packl4	.l2	b23, b7, b8
	stdw	.d1t1	a9:a8, *a28++[2]
||	stdw	.d2t2	b9:b8, *-b11[1]
	nop	1
	b	.s2	.Ldone_k_fl_1s
	nop	5

; k_fl_2s: 70 instructions, 9 cycles per iteration (the units allow 9), 4 iterations overlap
;   k: ym yo yk cm co ck pa pb pc qa qb h0 h1 h2 h3
	.global	k_fl_2s
	.section .text.k_fl_2s,"ax",@progbits
	.align	5
k_fl_2s:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-32, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	4, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	stw	.d2t2	b3, *+b15[3]
	stw	.d2t2	b10, *+b15[4]
	stw	.d2t2	b11, *+b15[5]
	stw	.d2t2	b12, *+b15[6]
	stw	.d2t2	b13, *+b15[7]
	ldw	.d1t1	*+a0[0], a25
||	ldw	.d2t2	*+b1[1], b30
	ldw	.d1t1	*+a0[1], a1
||	ldw	.d2t2	*+b1[2], b29
	ldw	.d1t1	*+a0[2], a28
||	ldw	.d2t2	*+b1[3], b13
	ldw	.d1t1	*+a0[3], a30
||	ldw	.d2t2	*+b1[5], b31
	ldw	.d1t1	*+a0[4], a3
||	ldw	.d2t2	*+b1[10], b11
	ldw	.d1t1	*+a0[5], a29
||	ldw	.d2t2	*+b1[11], b27
	ldw	.d1t1	*+a0[6], a26
||	ldw	.d2t2	*+b1[12], b28
	ldw	.d1t1	*+a0[8], a31
||	ldw	.d2t2	*+b1[14], b26
	ldw	.d1t1	*+a0[13], a24
||	ldw	.d2t2	*+b1[7], b0
	ldw	.d1t1	*+a0[9], a0
||	ldw	.d2t2	*+b1[0], b1
||	[b0]	b	.s2	.Lflat_k_fl_2s
	nop	4
	add	.l1x	-5, b2, a27
	nop	3
	ldndw	.d2t1	*b0++[1], a7:a6
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
	nop	1
	ldndw	.d1t2	*a26++[1], b21:b20
	nop	2
	ldndw	.d1t2	*a31++[1], b23:b22
	nop	1
	add	.d2x	b20, a7, b10
||	mpyu4	.m2	b20, b1, b17:b16
	add	.d2x	b21, a6, b21
||	mpyu4	.m1x	a25, b21, a19:a18
||	mpyu4	.m2x	b1, a6, b25:b24
	ldndw	.d2t1	*b0++[1], a7:a6
||	mpyu4	.m1	a7, a25, a23:a22
	add	.d2	b10, b22, b21
||	add	.s2	b21, b23, b25
	ldndw	.d1t2	*a26++[1], b21:b20
||	add	.s2	b27, b21, b27
||	add	.d2	b28, b25, b28
||	mpyu4	.m1x	a30, b22, a9:a8
	add2	.l2	b17, b30, b22
||	add2	.s1	a18, a1, a7
||	add2	.s2	b24, b30, b17
	add	.s2	b26, b28, b26
||	mpyu4	.m2	b23, b13, b9:b8
||	mpy2	.m1	a7, a28, a5:a4
||	add2	.l2	b25, b30, b3
||	add2	.s1	a22, a1, a18
	ldndw	.d1t2	*a31++[1], b23:b22
||	add2	.d2	b16, b30, b23
||	mpy2	.m2	b17, b29, b5:b4
	add2	.d1	a9, a3, a9
||	mpy2	.m2	b22, b29, b7:b6
	add	.d2x	b20, a7, b10
||	add	.d1x	a24, b27, a24
||	mpyu4	.m2	b20, b1, b17:b16
||	add2	.s1	a19, a1, a21
||	mpy2	.m1	a18, a28, a17:a16
	add	.d2x	b21, a6, b21
||	add2	.d1	a8, a3, a8
||	mpyu4	.m1x	a25, b21, a19:a18
||	mpyu4	.m2x	b1, a6, b25:b24
||	add2	.s1	a23, a1, a2
	ldndw	.d2t1	*b0++[1], a7:a6
||	add2	.d1x	a3, b8, a16
||	mpy2	.m2	b23, b29, b21:b20
||	mpyu4	.m1	a7, a25, a23:a22
	add	.d2	b10, b22, b21
||	add	.s2	b21, b23, b25
||	mpy2	.m2x	b31, a9, b19:b18
||	mpy2	.m1	a16, a29, a21:a20
	ldndw	.d1t2	*a26++[1], b21:b20
||	add	.s2	b27, b21, b27
||	add	.d2	b28, b25, b28
||	mpyu4	.m1x	a30, b22, a9:a8
||	mpy2	.m2x	b31, a8, b17:b16
	add2	.l2	b17, b30, b22
||	add2	.s1	a18, a1, a7
||	mpy2	.m1	a21, a28, a17:a16
||	add2	.s2	b24, b30, b17
||	mpy2	.m2	b3, b29, b7:b6
	add	.s2	b26, b28, b26
||	mpyu4	.m2	b23, b13, b9:b8
||	add2	.l1x	a3, b9, a9
||	mpy2	.m1	a7, a28, a5:a4
||	add2	.l2	b25, b30, b3
||	add2	.s1	a22, a1, a18
	ldndw	.d1t2	*a31++[1], b23:b22
||	mpy2	.m1	a9, a29, a19:a18
||	add2	.d2	b16, b30, b23
||	packh2	.s2	b6, b19, b12
||	packh2	.l2	b7, b18, b25
||	packh2	.l1	a5, a20, a22
||	mpy2	.m2	b17, b29, b5:b4
||	packh2	.s1	a17, a20, a5
.Lloop_k_fl_2s:
	add2	.d1	a9, a3, a9
||	packh2	.l2	b20, b17, b24
||	packh2	.s2	b21, b16, b22
||	mpy2	.m2	b22, b29, b7:b6
||	packh2	.l1	a4, a21, a2
||	packh2	.s1	a16, a21, a21
||	mpy2	.m1	a2, a28, a23:a22
	add	.d2x	b20, a7, b10
||	add	.d1x	a24, b27, a24
||	mpyu4	.m2	b20, b1, b17:b16
||	add2	.s1	a19, a1, a21
||	packh2	.s2	b4, b17, b18
||	packh2	.l2	b7, b18, b20
||	mpy2	.m1	a18, a28, a17:a16
||	packl4	.l1	a21, a5, a20
	add	.d2x	b21, a6, b21
||	add2	.d1	a8, a3, a8
||	packl4	.l2	b12, b25, b17
||	mpyu4	.m1x	a25, b21, a19:a18
||	packl4	.l1	a2, a22, a6
||	mpyu4	.m2x	b1, a6, b25:b24
||	packh2	.s2	b5, b16, b25
||	add2	.s1	a23, a1, a2
	ldndw	.d2t1	*b0++[1], a7:a6
||	add2	.d1x	a3, b8, a16
||	mpy2	.m2	b23, b29, b21:b20
||	packl4	.l2	b24, b22, b16
||	packh2	.l1	a16, a19, a7
||	packh2	.s2	b6, b19, b19
||	mpyu4	.m1	a7, a25, a23:a22
||	bdec	.s1	.Lloop_k_fl_2s, a27
	add	.d2	b10, b22, b21
||	add	.s2	b21, b23, b25
||	mpy2	.m2x	b31, a9, b19:b18
||	mpy2	.m1	a16, a29, a21:a20
||	packh2	.l1	a17, a18, a19
||	stdw	.d1t2	b17:b16, *a0++[2]
||	packl4	.l2	b18, b25, b18
||	packh2	.s1	a22, a19, a9
	ldndw	.d1t2	*a26++[1], b21:b20
||	add	.s2	b27, b21, b27
||	add	.d2	b28, b25, b28
||	mpyu4	.m1x	a30, b22, a9:a8
||	mpy2	.m2x	b31, a8, b17:b16
||	packl4	.l1	a7, a19, a7
||	packl4	.l2	b19, b20, b19
||	packh2	.s1	a23, a18, a23
	add2	.l2	b17, b30, b22
||	add2	.s1	a18, a1, a7
||	mpy2	.m1	a21, a28, a17:a16
||	stdw	.d1t1	a7:a6, *-a0[1]
||	add2	.s2	b24, b30, b17
||	mpy2	.m2	b3, b29, b7:b6
||	packl4	.l1	a9, a23, a21
||	stdw	.d2t2	b19:b18, *b11++[2]
	add	.s2	b26, b28, b26
||	mpyu4	.m2	b23, b13, b9:b8
||	add2	.l1x	a3, b9, a9
||	mpy2	.m1	a7, a28, a5:a4
||	add2	.l2	b25, b30, b3
||	add2	.s1	a22, a1, a18
||	stdw	.d2t1	a21:a20, *-b11[1]
	ldndw	.d1t2	*a31++[1], b23:b22
||	mpy2	.m1	a9, a29, a19:a18
||	add2	.d2	b16, b30, b23
||	packh2	.s2	b6, b19, b12
||	packh2	.l2	b7, b18, b25
||	packh2	.l1	a5, a20, a22
||	mpy2	.m2	b17, b29, b5:b4
||	packh2	.s1	a17, a20, a5
; epilog
	add2	.d1	a9, a3, a9
||	packh2	.l2	b20, b17, b24
||	packh2	.s2	b21, b16, b22
||	mpy2	.m2	b22, b29, b7:b6
||	packh2	.l1	a4, a21, a2
||	packh2	.s1	a16, a21, a21
||	mpy2	.m1	a2, a28, a23:a22
	add	.d2x	b20, a7, b10
||	add	.d1x	a24, b27, a24
||	mpyu4	.m2	b20, b1, b17:b16
||	add2	.s1	a19, a1, a21
||	packh2	.s2	b4, b17, b18
||	packh2	.l2	b7, b18, b20
||	mpy2	.m1	a18, a28, a17:a16
||	packl4	.l1	a21, a5, a20
	add	.d2x	b21, a6, b21
||	add2	.d1	a8, a3, a8
||	packl4	.l2	b12, b25, b17
||	mpyu4	.m1x	a25, b21, a19:a18
||	packl4	.l1	a2, a22, a6
||	mpyu4	.m2x	b1, a6, b25:b24
||	packh2	.s2	b5, b16, b25
||	add2	.s1	a23, a1, a2
	add2	.d1x	a3, b8, a16
||	mpy2	.m2	b23, b29, b21:b20
||	packl4	.l2	b24, b22, b16
||	packh2	.l1	a16, a19, a7
||	packh2	.s2	b6, b19, b19
||	mpyu4	.m1	a7, a25, a23:a22
	add	.d2	b10, b22, b21
||	add	.s2	b21, b23, b25
||	mpy2	.m2x	b31, a9, b19:b18
||	mpy2	.m1	a16, a29, a21:a20
||	packh2	.l1	a17, a18, a19
||	stdw	.d1t2	b17:b16, *a0++[2]
||	packl4	.l2	b18, b25, b18
||	packh2	.s1	a22, a19, a9
	add	.s2	b27, b21, b27
||	add	.d2	b28, b25, b28
||	mpyu4	.m1x	a30, b22, a9:a8
||	mpy2	.m2x	b31, a8, b17:b16
||	packl4	.l1	a7, a19, a7
||	packl4	.l2	b19, b20, b19
||	packh2	.s1	a23, a18, a23
	add2	.l2	b17, b30, b22
||	add2	.s1	a18, a1, a7
||	mpy2	.m1	a21, a28, a17:a16
||	stdw	.d1t1	a7:a6, *-a0[1]
||	add2	.s2	b24, b30, b17
||	mpy2	.m2	b3, b29, b7:b6
||	packl4	.l1	a9, a23, a21
||	stdw	.d2t2	b19:b18, *b11++[2]
	add	.s2	b26, b28, b26
||	mpyu4	.m2	b23, b13, b9:b8
||	add2	.l1x	a3, b9, a9
||	mpy2	.m1	a7, a28, a5:a4
||	add2	.l2	b25, b30, b3
||	add2	.s1	a22, a1, a18
||	stdw	.d2t1	a21:a20, *-b11[1]
	mpy2	.m1	a9, a29, a19:a18
||	add2	.d2	b16, b30, b23
||	packh2	.s2	b6, b19, b12
||	packh2	.l2	b7, b18, b25
||	packh2	.l1	a5, a20, a22
||	mpy2	.m2	b17, b29, b5:b4
||	packh2	.s1	a17, a20, a5
	add2	.d1	a9, a3, a9
||	packh2	.l2	b20, b17, b24
||	packh2	.s2	b21, b16, b22
||	mpy2	.m2	b22, b29, b7:b6
||	packh2	.l1	a4, a21, a2
||	packh2	.s1	a16, a21, a21
||	mpy2	.m1	a2, a28, a23:a22
	add	.d1x	a24, b27, a24
||	add2	.s1	a19, a1, a21
||	packh2	.s2	b4, b17, b18
||	packh2	.l2	b7, b18, b20
||	mpy2	.m1	a18, a28, a17:a16
||	packl4	.l1	a21, a5, a20
	add2	.d1	a8, a3, a8
||	packl4	.l2	b12, b25, b17
||	packl4	.l1	a2, a22, a6
||	packh2	.s2	b5, b16, b25
||	add2	.s1	a23, a1, a2
	add2	.d1x	a3, b8, a16
||	mpy2	.m2	b23, b29, b21:b20
||	packl4	.l2	b24, b22, b16
||	packh2	.l1	a16, a19, a7
||	packh2	.s2	b6, b19, b19
	mpy2	.m2x	b31, a9, b19:b18
||	mpy2	.m1	a16, a29, a21:a20
||	packh2	.l1	a17, a18, a19
||	stdw	.d1t2	b17:b16, *a0++[2]
||	packl4	.l2	b18, b25, b18
||	packh2	.s1	a22, a19, a9
	mpy2	.m2x	b31, a8, b17:b16
||	packl4	.l1	a7, a19, a7
||	packl4	.l2	b19, b20, b19
||	packh2	.s1	a23, a18, a23
	mpy2	.m1	a21, a28, a17:a16
||	stdw	.d1t1	a7:a6, *-a0[1]
||	mpy2	.m2	b3, b29, b7:b6
||	packl4	.l1	a9, a23, a21
||	stdw	.d2t2	b19:b18, *b11++[2]
	add2	.l1x	a3, b9, a9
||	stdw	.d2t1	a21:a20, *-b11[1]
	mpy2	.m1	a9, a29, a19:a18
||	packh2	.s2	b6, b19, b12
||	packh2	.l2	b7, b18, b25
||	packh2	.l1	a5, a20, a22
||	packh2	.s1	a17, a20, a5
	packh2	.l2	b20, b17, b24
||	packh2	.s2	b21, b16, b22
||	packh2	.l1	a4, a21, a2
||	packh2	.s1	a16, a21, a21
||	mpy2	.m1	a2, a28, a23:a22
	packh2	.s2	b4, b17, b18
||	packh2	.l2	b7, b18, b20
||	packl4	.l1	a21, a5, a20
	packl4	.l2	b12, b25, b17
||	packl4	.l1	a2, a22, a6
||	packh2	.s2	b5, b16, b25
	packl4	.l2	b24, b22, b16
||	packh2	.l1	a16, a19, a7
||	packh2	.s2	b6, b19, b19
	packh2	.l1	a17, a18, a19
||	stdw	.d1t2	b17:b16, *a0++[2]
||	packl4	.l2	b18, b25, b18
||	packh2	.s1	a22, a19, a9
	packl4	.l1	a7, a19, a7
||	packl4	.l2	b19, b20, b19
||	packh2	.s1	a23, a18, a23
	stdw	.d1t1	a7:a6, *-a0[1]
||	packl4	.l1	a9, a23, a21
||	stdw	.d2t2	b19:b18, *b11++[2]
	stdw	.d2t1	a21:a20, *-b11[1]
.Ldone_k_fl_2s:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	stw	.d2t2	b27, *+b2[11]
	stw	.d2t2	b28, *+b2[12]
	stw	.d2t1	a24, *+b2[13]
	stw	.d2t2	b26, *+b2[14]
	ldw	.d2t2	*+b15[3], b3
	ldw	.d2t2	*+b15[4], b10
	ldw	.d2t2	*+b15[5], b11
	ldw	.d2t2	*+b15[6], b12
	ldw	.d2t2	*+b15[7], b13
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	32, b15
	nop	1
.Lflat_k_fl_2s:		; n < 4
	add	.l1x	-2, b2, a27
.Lfl_k_fl_2s:
	nop	3
	ldndw	.d2t1	*b0++[1], a7:a6
	nop	1
	ldndw	.d1t2	*a26++[1], b21:b20
	nop	2
	ldndw	.d1t2	*a31++[1], b23:b22
	nop	1
	add	.d2x	b20, a7, b10
||	mpyu4	.m2	b20, b1, b17:b16
	add	.d2x	b21, a6, b21
||	mpyu4	.m1x	a25, b21, a19:a18
||	mpyu4	.m2x	b1, a6, b25:b24
	mpyu4	.m1	a7, a25, a23:a22
	add	.d2	b10, b22, b21
||	add	.s2	b21, b23, b25
	add	.s2	b27, b21, b27
||	add	.d2	b28, b25, b28
||	mpyu4	.m1x	a30, b22, a9:a8
	add2	.l2	b17, b30, b22
||	add2	.s1	a18, a1, a7
||	add2	.s2	b24, b30, b17
	add	.s2	b26, b28, b26
||	mpyu4	.m2	b23, b13, b9:b8
||	mpy2	.m1	a7, a28, a5:a4
||	add2	.l2	b25, b30, b3
||	add2	.s1	a22, a1, a18
	add2	.d2	b16, b30, b23
||	mpy2	.m2	b17, b29, b5:b4
	add2	.d1	a9, a3, a9
||	mpy2	.m2	b22, b29, b7:b6
	add	.d1x	a24, b27, a24
||	add2	.s1	a19, a1, a21
||	mpy2	.m1	a18, a28, a17:a16
	add2	.d1	a8, a3, a8
||	add2	.s1	a23, a1, a2
	add2	.d1x	a3, b8, a16
||	mpy2	.m2	b23, b29, b21:b20
	mpy2	.m2x	b31, a9, b19:b18
||	mpy2	.m1	a16, a29, a21:a20
	mpy2	.m2x	b31, a8, b17:b16
	mpy2	.m1	a21, a28, a17:a16
||	mpy2	.m2	b3, b29, b7:b6
	add2	.l1x	a3, b9, a9
	mpy2	.m1	a9, a29, a19:a18
||	packh2	.s2	b6, b19, b12
||	packh2	.l2	b7, b18, b25
||	packh2	.l1	a5, a20, a22
||	packh2	.s1	a17, a20, a5
	packh2	.l2	b20, b17, b24
||	packh2	.s2	b21, b16, b22
||	packh2	.l1	a4, a21, a2
||	packh2	.s1	a16, a21, a21
||	mpy2	.m1	a2, a28, a23:a22
	packh2	.s2	b4, b17, b18
||	packh2	.l2	b7, b18, b20
||	packl4	.l1	a21, a5, a20
	packl4	.l2	b12, b25, b17
||	packl4	.l1	a2, a22, a6
||	packh2	.s2	b5, b16, b25
||	bdec	.s1	.Lfl_k_fl_2s, a27
	packl4	.l2	b24, b22, b16
||	packh2	.l1	a16, a19, a7
||	packh2	.s2	b6, b19, b19
	packh2	.l1	a17, a18, a19
||	stdw	.d1t2	b17:b16, *a0++[2]
||	packl4	.l2	b18, b25, b18
||	packh2	.s1	a22, a19, a9
	packl4	.l1	a7, a19, a7
||	packl4	.l2	b19, b20, b19
||	packh2	.s1	a23, a18, a23
	stdw	.d1t1	a7:a6, *-a0[1]
||	packl4	.l1	a9, a23, a21
||	stdw	.d2t2	b19:b18, *b11++[2]
	stdw	.d2t1	a21:a20, *-b11[1]
	b	.s2	.Ldone_k_fl_2s
	nop	5

; k_fl_3s: 70 instructions, 9 cycles per iteration (the units allow 9), 5 iterations overlap
;   k: ym yo yk cm co ck pa pb pc qa qb h0 h1 h2 h3
	.global	k_fl_3s
	.section .text.k_fl_3s,"ax",@progbits
	.align	5
k_fl_3s:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-48, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	5, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	stw	.d2t1	a10, *+b15[3]
	stw	.d2t1	a11, *+b15[4]
	stw	.d2t1	a12, *+b15[5]
	stw	.d2t1	a13, *+b15[6]
	stw	.d2t1	a15, *+b15[7]
	stw	.d2t2	b3, *+b15[8]
	stw	.d2t2	b10, *+b15[9]
	stw	.d2t2	b11, *+b15[10]
	stw	.d2t2	b12, *+b15[11]
	stw	.d2t2	b13, *+b15[12]
	ldw	.d2t2	*+b1[0], b29
	ldw	.d1t1	*+a0[0], a25
||	ldw	.d2t2	*+b1[1], b31
	ldw	.d1t1	*+a0[1], a27
||	ldw	.d2t2	*+b1[3], b3
	ldw	.d1t1	*+a0[2], a29
||	ldw	.d2t2	*+b1[4], b26
	ldw	.d1t1	*+a0[5], a1
||	ldw	.d2t2	*+b1[5], b30
	ldw	.d1t1	*+a0[7], a26
||	ldw	.d2t2	*+b1[8], b27
	ldw	.d1t1	*+a0[9], a28
||	ldw	.d2t2	*+b1[10], b11
	ldw	.d1t1	*+a0[11], a24
||	ldw	.d2t2	*+b1[13], b28
	ldw	.d1t1	*+a0[12], a3
||	ldw	.d2t2	*+b1[6], b0
	ldw	.d1t1	*+a0[14], a31
||	ldw	.d2t2	*+b1[2], b1
||	[b0]	b	.s2	.Lflat_k_fl_3s
	nop	4
	add	.l1x	-6, b2, a30
	nop	6
	ldndw	.d1t1	*a26++[1], a17:a16
||	nop
	ldndw	.d2t1	*b0++[1], a21:a20
	nop	1
	ldndw	.d2t2	*b27++[1], b21:b20
	nop	1
	mpyu4	.m2x	b29, a17, b5:b4
	add	.l1	a20, a17, a12
||	mpyu4	.m1	a20, a25, a17:a16
	nop	1
	add	.d1	a21, a16, a6
||	mpyu4	.m1	a16, a25, a19:a18
	ldndw	.d1t1	*a26++[1], a17:a16
||	mpyu4	.m2x	b29, a21, b19:b18
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a6, b21, a15
||	mpyu4	.m2	b20, b3, b21:b20
	add	.s1	a3, a15, a3
||	mpyu4	.m2	b21, b3, b23:b22
	ldndw	.d2t2	*b27++[1], b21:b20
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
	add	.s1	a31, a3, a31
||	add2	.d1	a16, a27, a13
	add	.s1x	a24, b10, a24
||	add2	.d2	b19, b31, b19
||	mpyu4	.m2x	b29, a17, b5:b4
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	add2	.d1	a19, a27, a0
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a6
||	mpyu4	.m1	a16, a25, a19:a18
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b17:b16
	ldndw	.d1t1	*a26++[1], a17:a16
||	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	mpy2	.m1	a15, a29, a5:a4
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a6, b21, a15
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	add2	.s2	b18, b31, b20
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a15, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b23, b24, b25
||	packh2	.l2	b22, b25, b21
	ldndw	.d2t2	*b27++[1], b21:b20
||	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packh2	.s2	b22, b17, b7
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b25, b21, b17
	add	.s1x	a24, b10, a24
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	mpyu4	.m2x	b29, a17, b5:b4
||	packh2	.s2	b23, b16, b25
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
||	packl4	.l2	b25, b7, b9
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a9, a22, a20
||	packh2	.l1	a8, a23, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a6
||	packh2	.s1	a19, a6, a10
||	packh2	.l2	b7, b24, b25
||	packh2	.s2	b6, b25, b23
||	mpyu4	.m1	a16, a25, a19:a18
||	packh2	.l1	a19, a4, a4
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b17:b16
	ldndw	.d1t1	*a26++[1], a17:a16
||	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	packl4	.l2	b25, b23, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a18, a5, a5
||	packh2	.s1	a8, a23, a19
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a6, b21, a15
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a18, a7, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a9, a22, a9
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a15, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b23, b24, b25
||	packh2	.l2	b22, b25, b21
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a9, a19, a9
.Lloop_k_fl_3s:
	ldndw	.d2t2	*b27++[1], b21:b20
||	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packl4	.l1	a4, a5, a8
||	packh2	.l2x	b7, a6, b22
||	packh2	.s2	b22, b17, b7
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b25, b21, b17
||	packh2	.s2x	b6, a7, b25
||	stdw	.d2t1	a9:a8, *b11++[2]
	add	.s1x	a24, b10, a24
||	packl4	.l1	a20, a11, a9
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	mpyu4	.m2x	b29, a17, b5:b4
||	packl4	.l2	b22, b25, b8
||	packh2	.s2	b23, b16, b25
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
||	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b25, b7, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
||	bdec	.s1	.Lloop_k_fl_3s, a30
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a9, a22, a20
||	packh2	.l1	a8, a23, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a6
||	packh2	.s1	a19, a6, a10
||	packh2	.l2	b7, b24, b25
||	packh2	.s2	b6, b25, b23
||	mpyu4	.m1	a16, a25, a19:a18
||	packh2	.l1	a19, a4, a4
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b17:b16
	ldndw	.d1t1	*a26++[1], a17:a16
||	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	packl4	.l2	b25, b23, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a18, a5, a5
||	packh2	.s1	a8, a23, a19
	ldndw	.d2t1	*b0++[1], a21:a20
||	add	.l2x	b20, a12, b10
||	add	.d1x	a6, b21, a15
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a18, a7, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a9, a22, a9
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a15, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b23, b24, b25
||	packh2	.l2	b22, b25, b21
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a9, a19, a9
; epilog
	ldndw	.d2t2	*b27++[1], b21:b20
||	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packl4	.l1	a4, a5, a8
||	packh2	.l2x	b7, a6, b22
||	packh2	.s2	b22, b17, b7
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b25, b21, b17
||	packh2	.s2x	b6, a7, b25
||	stdw	.d2t1	a9:a8, *b11++[2]
	add	.s1x	a24, b10, a24
||	packl4	.l1	a20, a11, a9
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	mpyu4	.m2x	b29, a17, b5:b4
||	packl4	.l2	b22, b25, b8
||	packh2	.s2	b23, b16, b25
	add	.l1	a20, a17, a12
||	add2	.s2	b23, b26, b19
||	mpyu4	.m1	a20, a25, a17:a16
||	mpy2	.m2	b19, b1, b25:b24
||	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b25, b7, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a9, a22, a20
||	packh2	.l1	a8, a23, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	add	.d1	a21, a16, a6
||	packh2	.s1	a19, a6, a10
||	packh2	.l2	b7, b24, b25
||	packh2	.s2	b6, b25, b23
||	mpyu4	.m1	a16, a25, a19:a18
||	packh2	.l1	a19, a4, a4
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b17:b16
	add2	.s2	b22, b26, b12
||	mpyu4	.m2x	b29, a21, b19:b18
||	packl4	.l2	b25, b23, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a18, a5, a5
||	packh2	.s1	a8, a23, a19
	add	.l2x	b20, a12, b10
||	add	.d1x	a6, b21, a15
||	mpyu4	.m2	b20, b3, b21:b20
||	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a18, a7, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a9, a22, a9
	add	.d2x	b28, a24, b28
||	add	.s1	a3, a15, a3
||	mpyu4	.m2	b21, b3, b23:b22
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b23, b24, b25
||	packh2	.l2	b22, b25, b21
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a9, a19, a9
	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
||	packl4	.l1	a4, a5, a8
||	packh2	.l2x	b7, a6, b22
||	packh2	.s2	b22, b17, b7
	add	.s1	a31, a3, a31
||	mpy2	.m1x	a1, b8, a19:a18
||	add2	.d1	a16, a27, a13
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b25, b21, b17
||	packh2	.s2x	b6, a7, b25
||	stdw	.d2t1	a9:a8, *b11++[2]
	add	.s1x	a24, b10, a24
||	packl4	.l1	a20, a11, a9
||	add2	.d2	b19, b31, b19
||	mpy2	.m1	a0, a29, a23:a22
||	packl4	.l2	b22, b25, b8
||	packh2	.s2	b23, b16, b25
	add2	.s2	b23, b26, b19
||	mpy2	.m2	b19, b1, b25:b24
||	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b25, b7, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	packh2	.s1	a9, a22, a20
||	packh2	.l1	a8, a23, a11
||	add2	.d1	a19, a27, a0
||	mpy2	.m1x	a29, b13, a7:a6
||	add2	.l2	b5, b31, b5
	packh2	.s1	a19, a6, a10
||	packh2	.l2	b7, b24, b25
||	packh2	.s2	b6, b25, b23
||	packh2	.l1	a19, a4, a4
||	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b17:b16
	add2	.s2	b22, b26, b12
||	packl4	.l2	b25, b23, b16
||	mpy2	.m1	a15, a29, a5:a4
||	packh2	.l1	a18, a5, a5
||	packh2	.s1	a8, a23, a19
	mpy2	.m1	a13, a29, a7:a6
||	packh2	.s1	a18, a7, a13
||	add2	.s2	b18, b31, b20
||	packh2	.l1	a9, a22, a9
	add	.d2x	b28, a24, b28
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b23, b24, b25
||	packh2	.l2	b22, b25, b21
||	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a9, a19, a9
	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	packl4	.l1	a4, a5, a8
||	packh2	.l2x	b7, a6, b22
||	packh2	.s2	b22, b17, b7
	mpy2	.m1x	a1, b8, a19:a18
||	packl4	.l1	a10, a13, a8
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b25, b21, b17
||	packh2	.s2x	b6, a7, b25
||	stdw	.d2t1	a9:a8, *b11++[2]
	packl4	.l1	a20, a11, a9
||	mpy2	.m1	a0, a29, a23:a22
||	packl4	.l2	b22, b25, b8
||	packh2	.s2	b23, b16, b25
	stdw	.d1t1	a9:a8, *a28++[2]
||	packl4	.l2	b25, b7, b9
||	stdw	.d2t2	b9:b8, *-b11[1]
	packh2	.s1	a9, a22, a20
||	packh2	.l1	a8, a23, a11
||	mpy2	.m1x	a29, b13, a7:a6
	packh2	.s1	a19, a6, a10
||	packh2	.l2	b7, b24, b25
||	packh2	.s2	b6, b25, b23
||	packh2	.l1	a19, a4, a4
	packl4	.l2	b25, b23, b16
||	packh2	.l1	a18, a5, a5
||	packh2	.s1	a8, a23, a19
	packh2	.s1	a18, a7, a13
||	packh2	.l1	a9, a22, a9
	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a9, a19, a9
	packl4	.l1	a4, a5, a8
||	packh2	.l2x	b7, a6, b22
	packl4	.l1	a10, a13, a8
||	packh2	.s2x	b6, a7, b25
||	stdw	.d2t1	a9:a8, *b11++[2]
	packl4	.l1	a20, a11, a9
||	packl4	.l2	b22, b25, b8
	stdw	.d1t1	a9:a8, *a28++[2]
||	stdw	.d2t2	b9:b8, *-b11[1]
.Ldone_k_fl_3s:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	stw	.d2t1	a24, *+b2[11]
	stw	.d2t1	a3, *+b2[12]
	stw	.d2t2	b28, *+b2[13]
	stw	.d2t1	a31, *+b2[14]
	ldw	.d2t1	*+b15[3], a10
	ldw	.d2t1	*+b15[4], a11
	ldw	.d2t1	*+b15[5], a12
	ldw	.d2t1	*+b15[6], a13
	ldw	.d2t1	*+b15[7], a15
	ldw	.d2t2	*+b15[8], b3
	ldw	.d2t2	*+b15[9], b10
	ldw	.d2t2	*+b15[10], b11
	ldw	.d2t2	*+b15[11], b12
	ldw	.d2t2	*+b15[12], b13
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	48, b15
	nop	1
.Lflat_k_fl_3s:		; n < 5
	add	.l1x	-2, b2, a30
.Lfl_k_fl_3s:
	nop	6
	ldndw	.d1t1	*a26++[1], a17:a16
	ldndw	.d2t1	*b0++[1], a21:a20
	nop	1
	ldndw	.d2t2	*b27++[1], b21:b20
	nop	1
	mpyu4	.m2x	b29, a17, b5:b4
	add	.l1	a20, a17, a12
||	mpyu4	.m1	a20, a25, a17:a16
	nop	1
	add	.d1	a21, a16, a6
||	mpyu4	.m1	a16, a25, a19:a18
	mpyu4	.m2x	b29, a21, b19:b18
	add	.l2x	b20, a12, b10
||	add	.d1x	a6, b21, a15
||	mpyu4	.m2	b20, b3, b21:b20
	add	.s1	a3, a15, a3
||	mpyu4	.m2	b21, b3, b23:b22
	add2	.d1	a17, a27, a2
||	add2	.s1	a18, a27, a15
	add	.s1	a31, a3, a31
||	add2	.d1	a16, a27, a13
	add	.s1x	a24, b10, a24
||	add2	.d2	b19, b31, b19
	add2	.s2	b23, b26, b19
||	mpy2	.m2	b19, b1, b25:b24
	add2	.d2	b20, b26, b8
||	add2	.s2	b21, b26, b19
||	mpy2	.m2	b19, b30, b23:b22
||	add2	.d1	a19, a27, a0
||	add2	.l2	b5, b31, b5
	add2	.d2	b4, b31, b13
||	mpy2	.m2	b5, b1, b17:b16
	add2	.s2	b22, b26, b12
||	mpy2	.m1	a15, a29, a5:a4
	mpy2	.m1	a13, a29, a7:a6
||	add2	.s2	b18, b31, b20
	add	.d2x	b28, a24, b28
||	mpy2	.m1	a2, a29, a23:a22
||	packh2	.s2	b23, b24, b25
||	packh2	.l2	b22, b25, b21
	mpy2	.m1x	a1, b19, a9:a8
||	mpy2	.m2	b12, b30, b7:b6
||	packh2	.s2	b22, b17, b7
	mpy2	.m1x	a1, b8, a19:a18
||	mpy2	.m2	b20, b1, b25:b24
||	packl4	.l2	b25, b21, b17
	mpy2	.m1	a0, a29, a23:a22
||	packh2	.s2	b23, b16, b25
	packl4	.l2	b25, b7, b9
	packh2	.s1	a9, a22, a20
||	packh2	.l1	a8, a23, a11
||	mpy2	.m1x	a29, b13, a7:a6
	packh2	.s1	a19, a6, a10
||	packh2	.l2	b7, b24, b25
||	packh2	.s2	b6, b25, b23
||	packh2	.l1	a19, a4, a4
	packl4	.l2	b25, b23, b16
||	packh2	.l1	a18, a5, a5
||	packh2	.s1	a8, a23, a19
	packh2	.s1	a18, a7, a13
||	packh2	.l1	a9, a22, a9
	stdw	.d1t2	b17:b16, *+a28[1]
||	packl4	.l1	a9, a19, a9
||	bdec	.s1	.Lfl_k_fl_3s, a30
	packl4	.l1	a4, a5, a8
||	packh2	.l2x	b7, a6, b22
	packl4	.l1	a10, a13, a8
||	packh2	.s2x	b6, a7, b25
||	stdw	.d2t1	a9:a8, *b11++[2]
	packl4	.l1	a20, a11, a9
||	packl4	.l2	b22, b25, b8
	stdw	.d1t1	a9:a8, *a28++[2]
||	stdw	.d2t2	b9:b8, *-b11[1]
	nop	1
	b	.s2	.Ldone_k_fl_3s
	nop	5

; k_gx_0: 112 instructions, 15 cycles per iteration (the units allow 15), 5 iterations overlap
;   k: k1 k2 ke kt1 kt2 kte ky2 pa pb pc qa qb
	.global	k_gx_0
	.section .text.k_gx_0,"ax",@progbits
	.align	5
k_gx_0:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-48, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	5, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	stw	.d2t1	a10, *+b15[3]
	stw	.d2t1	a11, *+b15[4]
	stw	.d2t1	a13, *+b15[5]
	stw	.d2t1	a15, *+b15[6]
	stw	.d2t2	b3, *+b15[7]
	stw	.d2t2	b10, *+b15[8]
	stw	.d2t2	b11, *+b15[9]
	stw	.d2t2	b12, *+b15[10]
	stw	.d2t2	b13, *+b15[11]
	ldw	.d1t1	*+a0[0], a16
	ldw	.d1t1	*+a0[1], a1
||	ldw	.d2t2	*+b1[0], b27
	ldw	.d1t1	*+a0[3], a31
||	ldw	.d2t2	*+b1[1], b29
	ldw	.d1t1	*+a0[4], a29
||	ldw	.d2t2	*+b1[2], b31
	ldw	.d1t1	*+a0[6], a19
||	ldw	.d2t2	*+b1[3], b25
	ldw	.d1t1	*+a0[7], a21
||	ldw	.d2t2	*+b1[4], b18
	ldw	.d1t1	*+a0[8], a23
||	ldw	.d2t2	*+b1[5], b19
	ldw	.d1t1	*+a0[10], a25
||	ldw	.d2t2	*+b1[6], b21
	ldw	.d1t1	*+a0[11], a27
||	ldw	.d2t2	*+b1[9], b23
||	[b0]	b	.s2	.Lflat_k_gx_0
	nop	4
	add	.l2	-6, b2, b17
	nop	6
	ldndw	.d2t1	*b23++[1], a7:a6
||	nop
||	nop
	nop	3
	ldndw	.d1t2	*a23++[1], b5:b4
	unpklu4	.s1	a6, a26
	nop	2
	unpkhu4	.s1	a6, a6
	shl	.s1	a26, 2, a4
||	unpkhu4	.l2x	a7, b3
||	unpkhu4	.l1x	b4, a26
	shl	.s1	a6, 2, a17
||	unpklu4	.s2x	a7, b6
	unpklu4	.l1x	b4, a0
	ldndw	.d1t1	*a21++[1], a9:a8
||	dotp2	.m2x	b31, a17, b13
||	unpklu4	.s2	b5, b4
	nop	1
	dotp2	.m2x	b31, a4, b26
	ldndw	.d2t1	*b23++[1], a7:a6
||	mpylir	.m1	a0, a19, a30
	nop	1
	add	.d2	b13, b19, b11
||	mpylir	.m1	a26, a19, a11
	unpklu4	.l2x	a8, b0
||	unpkhu4	.l1	a8, a0
||	mpyhir	.m1	a0, a19, a2
||	mpyhir	.m2	b4, b21, b24
	ldndw	.d1t2	*a23++[1], b5:b4
||	shl	.s2	b6, 2, b8
||	mpyhir	.m1	a26, a19, a30
||	mpylir	.m2	b4, b21, b5
	unpklu4	.s1	a6, a26
||	dotp2	.m1	a4, a16, a5
||	unpkhu4	.l1	a9, a8
	dotp2	.m1	a4, a1, a0
||	dotp2	.m2	b8, b31, b28
||	unpklu4	.l1	a9, a9
	dotp2	.m1	a17, a16, a28
||	packh2	.s2	b11, b11, b9
||	mpyhir	.m2	b0, b21, b12
||	pack2	.l1	a2, a30, a2
||	unpkhu4	.l2	b5, b11
	add	.d2	b26, b19, b0
||	unpkhu4	.s1	a6, a6
||	mpylir	.m2	b0, b21, b11
||	mpyhir	.m1	a0, a19, a15
||	pack2	.l1	a30, a11, a30
||	pack2	.s2	b24, b5, b24
	shl	.s1	a26, 2, a4
||	dotp2	.m2	b8, b27, b30
||	unpkhu4	.l2x	a7, b3
||	shl	.s2	b3, 2, b26
||	mpylir	.m1	a0, a19, a10
||	unpkhu4	.l1x	b4, a26
	packh2	.l2	b0, b0, b7
||	shl	.s1	a6, 2, a17
||	dotp2	.m1	a17, a1, a24
||	unpklu4	.s2x	a7, b6
||	mpylir	.m2	b11, b21, b10
	add	.d1	a0, a29, a7
||	add	.d2	b28, b19, b0
||	unpklu4	.l1x	b4, a0
||	mpyhir	.m2	b11, b21, b28
	ldndw	.d1t1	*a21++[1], a9:a8
||	dotp2	.m2x	b31, a17, b13
||	pack2	.l2	b12, b11, b11
||	mpylir	.m1	a8, a19, a18
||	unpklu4	.s2	b5, b4
	add	.d1	a28, a31, a28
||	dotp2	.m2	b8, b29, b10
||	add2	.d2	b11, b7, b1
||	pack2	.l1	a15, a10, a8
||	mpyhir	.m1	a8, a19, a30
	add	.d1	a5, a31, a2
||	dotp2	.m2x	b31, a4, b26
||	add	.l2	b30, b25, b30
||	mpylir	.m1	a9, a19, a2
||	add2	.l1x	a2, b7, a20
	ldndw	.d2t1	*b23++[1], a7:a6
||	dotp2	.m2	b26, b29, b8
||	mpylir	.m1	a0, a19, a30
||	add2	.d1x	a30, b9, a3
	packh2	.l1	a7, a2, a24
||	add	.d1	a24, a29, a2
||	dotp2	.m2	b26, b27, b10
||	add2	.d2x	b9, a8, b22
||	mpyhir	.m1	a9, a19, a15
||	pack2	.l2	b28, b10, b28
	add	.d2	b13, b19, b11
||	packh2	.l1	a2, a28, a18
||	packh2	.l2	b0, b0, b13
||	dotp2	.m2	b26, b31, b9
||	pack2	.s1	a30, a18, a28
||	mpylir	.m1	a26, a19, a11
	add	.d2	b10, b18, b9
||	unpklu4	.l2x	a8, b0
||	unpkhu4	.l1	a8, a0
||	mpyhir	.m1	a0, a19, a2
||	mpyhir	.m2	b4, b21, b24
	ldndw	.d1t2	*a23++[1], b5:b4
||	shl	.s2	b6, 2, b8
||	add	.d2	b8, b18, b4
||	mpyhir	.m1	a26, a19, a30
||	mpylir	.m2	b4, b21, b5
	unpklu4	.s1	a6, a26
||	dotp2	.m1	a4, a16, a5
||	packh2	.s2	b9, b30, b16
||	add	.d2	b10, b25, b30
||	unpkhu4	.l1	a9, a8
	dotp2	.m1	a4, a1, a0
||	dotp2	.m2	b8, b31, b28
||	packh2	.l2	b4, b30, b30
||	unpklu4	.l1	a9, a9
||	pack2	.s1	a15, a2, a4
||	add2	.d2	b24, b13, b20
	dotp2	.m1	a17, a16, a28
||	packh2	.s2	b11, b11, b9
||	add	.d2	b9, b19, b13
||	mpyhir	.m2	b0, b21, b12
||	add2	.d1x	a4, b13, a22
||	pack2	.l1	a2, a30, a2
||	unpkhu4	.l2	b5, b11
	add	.d2	b26, b19, b0
||	unpkhu4	.s1	a6, a6
||	packh2	.l2	b13, b13, b13
||	mpylir	.m2	b0, b21, b11
||	mpyhir	.m1	a0, a19, a15
||	pack2	.l1	a30, a11, a30
||	pack2	.s2	b24, b5, b24
	shl	.s1	a26, 2, a4
||	dotp2	.m2	b8, b27, b30
||	unpkhu4	.l2x	a7, b3
||	shl	.s2	b3, 2, b26
||	mpylir	.m1	a0, a19, a10
||	unpkhu4	.l1x	b4, a26
||	add2	.d2	b28, b13, b10
	packh2	.l2	b0, b0, b7
||	shl	.s1	a6, 2, a17
||	dotp2	.m1	a17, a1, a24
||	unpklu4	.s2x	a7, b6
||	add2	.d1x	a28, b13, a11
||	pack2	.l1	a20, a24, a6
||	mpylir	.m2	b11, b21, b10
	add	.d1	a0, a29, a7
||	add	.d2	b28, b19, b0
||	unpklu4	.l1x	b4, a0
||	packh2	.s1	a20, a24, a13
||	mpyhir	.m2	b11, b21, b28
||	packh2	.l2	b10, b30, b13
||	pack2	.s2	b10, b30, b28
	ldndw	.d1t1	*a21++[1], a9:a8
||	dotp2	.m2x	b31, a17, b13
||	pack2	.l2	b12, b11, b11
||	mpylir	.m1	a8, a19, a18
||	packh2	.l1x	a11, b30, a20
||	pack2	.s1x	a11, b30, a11
||	unpklu4	.s2	b5, b4
	add	.d1	a28, a31, a28
||	dotp2	.m2	b8, b29, b10
||	add2	.d2	b11, b7, b1
||	packh2	.s2x	b1, a24, b11
||	pack2	.l2x	b1, a24, b8
||	pack2	.l1	a15, a10, a8
||	mpyhir	.m1	a8, a19, a30
||	spacku4	.s1	a13, a6, a6
	add	.d1	a5, a31, a2
||	dotp2	.m2x	b31, a4, b26
||	add	.l2	b30, b25, b30
||	mpylir	.m1	a9, a19, a2
||	spacku4	.s1	a20, a11, a5
||	add2	.l1x	a2, b7, a20
||	spacku4	.s2	b13, b28, b7
	ldndw	.d2t1	*b23++[1], a7:a6
||	dotp2	.m2	b26, b29, b8
||	packh2	.s2x	b22, a18, b22
||	pack2	.l2x	b22, a18, b12
||	mpylir	.m1	a0, a19, a30
||	add2	.d1x	a30, b9, a3
||	packh2	.l1	a3, a18, a11
||	pack2	.s1	a3, a18, a30
	packh2	.l1	a7, a2, a24
||	add	.d1	a24, a29, a2
||	dotp2	.m2	b26, b27, b10
||	add2	.d2x	b9, a8, b22
||	spacku4	.s2	b22, b12, b9
||	mpyhir	.m1	a9, a19, a15
||	spacku4	.s1	a11, a30, a7
||	pack2	.l2	b28, b10, b28
	add	.d2	b13, b19, b11
||	packh2	.l1	a2, a28, a18
||	packh2	.l2	b0, b0, b13
||	dotp2	.m2	b26, b31, b9
||	spacku4	.s2	b11, b8, b8
||	pack2	.s1	a30, a18, a28
||	mpylir	.m1	a26, a19, a11
||	stdw	.d1t1	a7:a6, *a27++[2]
	add	.d2	b10, b18, b9
||	unpklu4	.l2x	a8, b0
||	unpkhu4	.l1	a8, a0
||	stdw	.d1t2	b9:b8, *a25++[2]
||	mpyhir	.m1	a0, a19, a2
||	mpyhir	.m2	b4, b21, b24
	ldndw	.d1t2	*a23++[1], b5:b4
||	shl	.s2	b6, 2, b8
||	add	.d2	b8, b18, b4
||	packh2	.s1x	a22, b16, a22
||	pack2	.l1x	a22, b16, a13
||	mpyhir	.m1	a26, a19, a30
||	mpylir	.m2	b4, b21, b5
||	packh2	.l2	b20, b16, b6
	unpklu4	.s1	a6, a26
||	dotp2	.m1	a4, a16, a5
||	packh2	.s2	b9, b30, b16
||	add	.d2	b10, b25, b30
||	unpkhu4	.l1	a9, a8
||	pack2	.l2	b20, b16, b20
	dotp2	.m1	a4, a1, a0
||	dotp2	.m2	b8, b31, b28
||	packh2	.l2	b4, b30, b30
||	unpklu4	.l1	a9, a9
||	pack2	.s1	a15, a2, a4
||	add2	.d2	b24, b13, b20
||	spacku4	.s2	b6, b20, b6
	dotp2	.m1	a17, a16, a28
||	packh2	.s2	b11, b11, b9
||	add	.d2	b9, b19, b13
||	mpyhir	.m2	b0, b21, b12
||	add2	.d1x	a4, b13, a22
||	spacku4	.s1	a22, a13, a4
||	pack2	.l1	a2, a30, a2
||	unpkhu4	.l2	b5, b11
	add	.d2	b26, b19, b0
||	unpkhu4	.s1	a6, a6
||	packh2	.l2	b13, b13, b13
||	mpylir	.m2	b0, b21, b11
||	mpyhir	.m1	a0, a19, a15
||	stdw	.d1t1	a5:a4, *-a25[1]
||	pack2	.l1	a30, a11, a30
||	pack2	.s2	b24, b5, b24
.Lloop_k_gx_0:
	shl	.s1	a26, 2, a4
||	dotp2	.m2	b8, b27, b30
||	unpkhu4	.l2x	a7, b3
||	shl	.s2	b3, 2, b26
||	mpylir	.m1	a0, a19, a10
||	unpkhu4	.l1x	b4, a26
||	add2	.d2	b28, b13, b10
||	stdw	.d1t2	b7:b6, *-a27[1]
	packh2	.l2	b0, b0, b7
||	shl	.s1	a6, 2, a17
||	dotp2	.m1	a17, a1, a24
||	unpklu4	.s2x	a7, b6
||	add2	.d1x	a28, b13, a11
||	pack2	.l1	a20, a24, a6
||	mpylir	.m2	b11, b21, b10
	add	.d1	a0, a29, a7
||	add	.d2	b28, b19, b0
||	unpklu4	.l1x	b4, a0
||	packh2	.s1	a20, a24, a13
||	mpyhir	.m2	b11, b21, b28
||	packh2	.l2	b10, b30, b13
||	pack2	.s2	b10, b30, b28
	ldndw	.d1t1	*a21++[1], a9:a8
||	dotp2	.m2x	b31, a17, b13
||	pack2	.l2	b12, b11, b11
||	mpylir	.m1	a8, a19, a18
||	packh2	.l1x	a11, b30, a20
||	pack2	.s1x	a11, b30, a11
||	unpklu4	.s2	b5, b4
	add	.d1	a28, a31, a28
||	dotp2	.m2	b8, b29, b10
||	add2	.d2	b11, b7, b1
||	packh2	.s2x	b1, a24, b11
||	pack2	.l2x	b1, a24, b8
||	pack2	.l1	a15, a10, a8
||	mpyhir	.m1	a8, a19, a30
||	spacku4	.s1	a13, a6, a6
	add	.d1	a5, a31, a2
||	dotp2	.m2x	b31, a4, b26
||	add	.l2	b30, b25, b30
||	mpylir	.m1	a9, a19, a2
||	spacku4	.s1	a20, a11, a5
||	add2	.l1x	a2, b7, a20
||	spacku4	.s2	b13, b28, b7
	ldndw	.d2t1	*b23++[1], a7:a6
||	dotp2	.m2	b26, b29, b8
||	packh2	.s2x	b22, a18, b22
||	pack2	.l2x	b22, a18, b12
||	mpylir	.m1	a0, a19, a30
||	add2	.d1x	a30, b9, a3
||	packh2	.l1	a3, a18, a11
||	pack2	.s1	a3, a18, a30
	packh2	.l1	a7, a2, a24
||	add	.d1	a24, a29, a2
||	dotp2	.m2	b26, b27, b10
||	add2	.d2x	b9, a8, b22
||	spacku4	.s2	b22, b12, b9
||	mpyhir	.m1	a9, a19, a15
||	spacku4	.s1	a11, a30, a7
||	pack2	.l2	b28, b10, b28
	add	.d2	b13, b19, b11
||	packh2	.l1	a2, a28, a18
||	packh2	.l2	b0, b0, b13
||	dotp2	.m2	b26, b31, b9
||	spacku4	.s2	b11, b8, b8
||	pack2	.s1	a30, a18, a28
||	mpylir	.m1	a26, a19, a11
||	stdw	.d1t1	a7:a6, *a27++[2]
	add	.d2	b10, b18, b9
||	unpklu4	.l2x	a8, b0
||	unpkhu4	.l1	a8, a0
||	stdw	.d1t2	b9:b8, *a25++[2]
||	mpyhir	.m1	a0, a19, a2
||	mpyhir	.m2	b4, b21, b24
||	bdec	.s2	.Lloop_k_gx_0, b17
	ldndw	.d1t2	*a23++[1], b5:b4
||	shl	.s2	b6, 2, b8
||	add	.d2	b8, b18, b4
||	packh2	.s1x	a22, b16, a22
||	pack2	.l1x	a22, b16, a13
||	mpyhir	.m1	a26, a19, a30
||	mpylir	.m2	b4, b21, b5
||	packh2	.l2	b20, b16, b6
	unpklu4	.s1	a6, a26
||	dotp2	.m1	a4, a16, a5
||	packh2	.s2	b9, b30, b16
||	add	.d2	b10, b25, b30
||	unpkhu4	.l1	a9, a8
||	pack2	.l2	b20, b16, b20
	dotp2	.m1	a4, a1, a0
||	dotp2	.m2	b8, b31, b28
||	packh2	.l2	b4, b30, b30
||	unpklu4	.l1	a9, a9
||	pack2	.s1	a15, a2, a4
||	add2	.d2	b24, b13, b20
||	spacku4	.s2	b6, b20, b6
	dotp2	.m1	a17, a16, a28
||	packh2	.s2	b11, b11, b9
||	add	.d2	b9, b19, b13
||	mpyhir	.m2	b0, b21, b12
||	add2	.d1x	a4, b13, a22
||	spacku4	.s1	a22, a13, a4
||	pack2	.l1	a2, a30, a2
||	unpkhu4	.l2	b5, b11
	add	.d2	b26, b19, b0
||	unpkhu4	.s1	a6, a6
||	packh2	.l2	b13, b13, b13
||	mpylir	.m2	b0, b21, b11
||	mpyhir	.m1	a0, a19, a15
||	stdw	.d1t1	a5:a4, *-a25[1]
||	pack2	.l1	a30, a11, a30
||	pack2	.s2	b24, b5, b24
; epilog
	shl	.s1	a26, 2, a4
||	dotp2	.m2	b8, b27, b30
||	unpkhu4	.l2x	a7, b3
||	shl	.s2	b3, 2, b26
||	mpylir	.m1	a0, a19, a10
||	unpkhu4	.l1x	b4, a26
||	add2	.d2	b28, b13, b10
||	stdw	.d1t2	b7:b6, *-a27[1]
	packh2	.l2	b0, b0, b7
||	shl	.s1	a6, 2, a17
||	dotp2	.m1	a17, a1, a24
||	unpklu4	.s2x	a7, b6
||	add2	.d1x	a28, b13, a11
||	pack2	.l1	a20, a24, a6
||	mpylir	.m2	b11, b21, b10
	add	.d1	a0, a29, a7
||	add	.d2	b28, b19, b0
||	unpklu4	.l1x	b4, a0
||	packh2	.s1	a20, a24, a13
||	mpyhir	.m2	b11, b21, b28
||	packh2	.l2	b10, b30, b13
||	pack2	.s2	b10, b30, b28
	ldndw	.d1t1	*a21++[1], a9:a8
||	dotp2	.m2x	b31, a17, b13
||	pack2	.l2	b12, b11, b11
||	mpylir	.m1	a8, a19, a18
||	packh2	.l1x	a11, b30, a20
||	pack2	.s1x	a11, b30, a11
||	unpklu4	.s2	b5, b4
	add	.d1	a28, a31, a28
||	dotp2	.m2	b8, b29, b10
||	add2	.d2	b11, b7, b1
||	packh2	.s2x	b1, a24, b11
||	pack2	.l2x	b1, a24, b8
||	pack2	.l1	a15, a10, a8
||	mpyhir	.m1	a8, a19, a30
||	spacku4	.s1	a13, a6, a6
	add	.d1	a5, a31, a2
||	dotp2	.m2x	b31, a4, b26
||	add	.l2	b30, b25, b30
||	mpylir	.m1	a9, a19, a2
||	spacku4	.s1	a20, a11, a5
||	add2	.l1x	a2, b7, a20
||	spacku4	.s2	b13, b28, b7
	dotp2	.m2	b26, b29, b8
||	packh2	.s2x	b22, a18, b22
||	pack2	.l2x	b22, a18, b12
||	mpylir	.m1	a0, a19, a30
||	add2	.d1x	a30, b9, a3
||	packh2	.l1	a3, a18, a11
||	pack2	.s1	a3, a18, a30
	packh2	.l1	a7, a2, a24
||	add	.d1	a24, a29, a2
||	dotp2	.m2	b26, b27, b10
||	add2	.d2x	b9, a8, b22
||	spacku4	.s2	b22, b12, b9
||	mpyhir	.m1	a9, a19, a15
||	spacku4	.s1	a11, a30, a7
||	pack2	.l2	b28, b10, b28
	add	.d2	b13, b19, b11
||	packh2	.l1	a2, a28, a18
||	packh2	.l2	b0, b0, b13
||	dotp2	.m2	b26, b31, b9
||	spacku4	.s2	b11, b8, b8
||	pack2	.s1	a30, a18, a28
||	mpylir	.m1	a26, a19, a11
||	stdw	.d1t1	a7:a6, *a27++[2]
	add	.d2	b10, b18, b9
||	unpklu4	.l2x	a8, b0
||	unpkhu4	.l1	a8, a0
||	stdw	.d1t2	b9:b8, *a25++[2]
||	mpyhir	.m1	a0, a19, a2
||	mpyhir	.m2	b4, b21, b24
	shl	.s2	b6, 2, b8
||	add	.d2	b8, b18, b4
||	packh2	.s1x	a22, b16, a22
||	pack2	.l1x	a22, b16, a13
||	mpyhir	.m1	a26, a19, a30
||	mpylir	.m2	b4, b21, b5
||	packh2	.l2	b20, b16, b6
	dotp2	.m1	a4, a16, a5
||	packh2	.s2	b9, b30, b16
||	add	.d2	b10, b25, b30
||	unpkhu4	.l1	a9, a8
||	pack2	.l2	b20, b16, b20
	dotp2	.m1	a4, a1, a0
||	dotp2	.m2	b8, b31, b28
||	packh2	.l2	b4, b30, b30
||	unpklu4	.l1	a9, a9
||	pack2	.s1	a15, a2, a4
||	add2	.d2	b24, b13, b20
||	spacku4	.s2	b6, b20, b6
	dotp2	.m1	a17, a16, a28
||	packh2	.s2	b11, b11, b9
||	add	.d2	b9, b19, b13
||	mpyhir	.m2	b0, b21, b12
||	add2	.d1x	a4, b13, a22
||	spacku4	.s1	a22, a13, a4
||	pack2	.l1	a2, a30, a2
||	unpkhu4	.l2	b5, b11
	add	.d2	b26, b19, b0
||	packh2	.l2	b13, b13, b13
||	mpylir	.m2	b0, b21, b11
||	mpyhir	.m1	a0, a19, a15
||	stdw	.d1t1	a5:a4, *-a25[1]
||	pack2	.l1	a30, a11, a30
||	pack2	.s2	b24, b5, b24
	dotp2	.m2	b8, b27, b30
||	shl	.s2	b3, 2, b26
||	mpylir	.m1	a0, a19, a10
||	add2	.d2	b28, b13, b10
||	stdw	.d1t2	b7:b6, *-a27[1]
	packh2	.l2	b0, b0, b7
||	dotp2	.m1	a17, a1, a24
||	add2	.d1x	a28, b13, a11
||	pack2	.l1	a20, a24, a6
||	mpylir	.m2	b11, b21, b10
	add	.d1	a0, a29, a7
||	add	.d2	b28, b19, b0
||	packh2	.s1	a20, a24, a13
||	mpyhir	.m2	b11, b21, b28
||	packh2	.l2	b10, b30, b13
||	pack2	.s2	b10, b30, b28
	pack2	.l2	b12, b11, b11
||	mpylir	.m1	a8, a19, a18
||	packh2	.l1x	a11, b30, a20
||	pack2	.s1x	a11, b30, a11
	add	.d1	a28, a31, a28
||	dotp2	.m2	b8, b29, b10
||	add2	.d2	b11, b7, b1
||	packh2	.s2x	b1, a24, b11
||	pack2	.l2x	b1, a24, b8
||	pack2	.l1	a15, a10, a8
||	mpyhir	.m1	a8, a19, a30
||	spacku4	.s1	a13, a6, a6
	add	.d1	a5, a31, a2
||	add	.l2	b30, b25, b30
||	mpylir	.m1	a9, a19, a2
||	spacku4	.s1	a20, a11, a5
||	add2	.l1x	a2, b7, a20
||	spacku4	.s2	b13, b28, b7
	dotp2	.m2	b26, b29, b8
||	packh2	.s2x	b22, a18, b22
||	pack2	.l2x	b22, a18, b12
||	add2	.d1x	a30, b9, a3
||	packh2	.l1	a3, a18, a11
||	pack2	.s1	a3, a18, a30
	packh2	.l1	a7, a2, a24
||	add	.d1	a24, a29, a2
||	dotp2	.m2	b26, b27, b10
||	add2	.d2x	b9, a8, b22
||	spacku4	.s2	b22, b12, b9
||	mpyhir	.m1	a9, a19, a15
||	spacku4	.s1	a11, a30, a7
||	pack2	.l2	b28, b10, b28
	packh2	.l1	a2, a28, a18
||	packh2	.l2	b0, b0, b13
||	dotp2	.m2	b26, b31, b9
||	spacku4	.s2	b11, b8, b8
||	pack2	.s1	a30, a18, a28
||	stdw	.d1t1	a7:a6, *a27++[2]
	add	.d2	b10, b18, b9
||	stdw	.d1t2	b9:b8, *a25++[2]
	add	.d2	b8, b18, b4
||	packh2	.s1x	a22, b16, a22
||	pack2	.l1x	a22, b16, a13
||	packh2	.l2	b20, b16, b6
	packh2	.s2	b9, b30, b16
||	add	.d2	b10, b25, b30
||	pack2	.l2	b20, b16, b20
	packh2	.l2	b4, b30, b30
||	pack2	.s1	a15, a2, a4
||	add2	.d2	b24, b13, b20
||	spacku4	.s2	b6, b20, b6
	add	.d2	b9, b19, b13
||	add2	.d1x	a4, b13, a22
||	spacku4	.s1	a22, a13, a4
	packh2	.l2	b13, b13, b13
||	stdw	.d1t1	a5:a4, *-a25[1]
	add2	.d2	b28, b13, b10
||	stdw	.d1t2	b7:b6, *-a27[1]
	add2	.d1x	a28, b13, a11
||	pack2	.l1	a20, a24, a6
	packh2	.s1	a20, a24, a13
||	packh2	.l2	b10, b30, b13
||	pack2	.s2	b10, b30, b28
	packh2	.l1x	a11, b30, a20
||	pack2	.s1x	a11, b30, a11
	packh2	.s2x	b1, a24, b11
||	pack2	.l2x	b1, a24, b8
||	spacku4	.s1	a13, a6, a6
	spacku4	.s1	a20, a11, a5
||	spacku4	.s2	b13, b28, b7
	packh2	.s2x	b22, a18, b22
||	pack2	.l2x	b22, a18, b12
||	packh2	.l1	a3, a18, a11
||	pack2	.s1	a3, a18, a30
	spacku4	.s2	b22, b12, b9
||	spacku4	.s1	a11, a30, a7
	spacku4	.s2	b11, b8, b8
||	stdw	.d1t1	a7:a6, *a27++[2]
	stdw	.d1t2	b9:b8, *a25++[2]
	packh2	.s1x	a22, b16, a22
||	pack2	.l1x	a22, b16, a13
||	packh2	.l2	b20, b16, b6
	pack2	.l2	b20, b16, b20
	spacku4	.s2	b6, b20, b6
	spacku4	.s1	a22, a13, a4
	stdw	.d1t1	a5:a4, *-a25[1]
	stdw	.d1t2	b7:b6, *-a27[1]
.Ldone_k_gx_0:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t1	*+b15[3], a10
	ldw	.d2t1	*+b15[4], a11
	ldw	.d2t1	*+b15[5], a13
	ldw	.d2t1	*+b15[6], a15
	ldw	.d2t2	*+b15[7], b3
	ldw	.d2t2	*+b15[8], b10
	ldw	.d2t2	*+b15[9], b11
	ldw	.d2t2	*+b15[10], b12
	ldw	.d2t2	*+b15[11], b13
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	48, b15
	nop	1
.Lflat_k_gx_0:		; n < 5
	add	.l2	-2, b2, b17
.Lfl_k_gx_0:
	nop	6
	ldndw	.d2t1	*b23++[1], a7:a6
	nop	3
	ldndw	.d1t2	*a23++[1], b5:b4
	unpklu4	.s1	a6, a26
	nop	2
	unpkhu4	.s1	a6, a6
	shl	.s1	a26, 2, a4
||	unpkhu4	.l2x	a7, b3
||	unpkhu4	.l1x	b4, a26
	shl	.s1	a6, 2, a17
||	unpklu4	.s2x	a7, b6
	unpklu4	.l1x	b4, a0
	ldndw	.d1t1	*a21++[1], a9:a8
||	dotp2	.m2x	b31, a17, b13
||	unpklu4	.s2	b5, b4
	nop	1
	dotp2	.m2x	b31, a4, b26
	mpylir	.m1	a0, a19, a30
	nop	1
	add	.d2	b13, b19, b11
||	mpylir	.m1	a26, a19, a11
	unpklu4	.l2x	a8, b0
||	unpkhu4	.l1	a8, a0
||	mpyhir	.m1	a0, a19, a2
||	mpyhir	.m2	b4, b21, b24
	shl	.s2	b6, 2, b8
||	mpyhir	.m1	a26, a19, a30
||	mpylir	.m2	b4, b21, b5
	dotp2	.m1	a4, a16, a5
||	unpkhu4	.l1	a9, a8
	dotp2	.m1	a4, a1, a0
||	dotp2	.m2	b8, b31, b28
||	unpklu4	.l1	a9, a9
	dotp2	.m1	a17, a16, a28
||	packh2	.s2	b11, b11, b9
||	mpyhir	.m2	b0, b21, b12
||	pack2	.l1	a2, a30, a2
||	unpkhu4	.l2	b5, b11
	add	.d2	b26, b19, b0
||	mpylir	.m2	b0, b21, b11
||	mpyhir	.m1	a0, a19, a15
||	pack2	.l1	a30, a11, a30
||	pack2	.s2	b24, b5, b24
	dotp2	.m2	b8, b27, b30
||	shl	.s2	b3, 2, b26
||	mpylir	.m1	a0, a19, a10
	packh2	.l2	b0, b0, b7
||	dotp2	.m1	a17, a1, a24
||	mpylir	.m2	b11, b21, b10
	add	.d1	a0, a29, a7
||	add	.d2	b28, b19, b0
||	mpyhir	.m2	b11, b21, b28
	pack2	.l2	b12, b11, b11
||	mpylir	.m1	a8, a19, a18
	add	.d1	a28, a31, a28
||	dotp2	.m2	b8, b29, b10
||	add2	.d2	b11, b7, b1
||	pack2	.l1	a15, a10, a8
||	mpyhir	.m1	a8, a19, a30
	add	.d1	a5, a31, a2
||	add	.l2	b30, b25, b30
||	mpylir	.m1	a9, a19, a2
||	add2	.l1x	a2, b7, a20
	dotp2	.m2	b26, b29, b8
||	add2	.d1x	a30, b9, a3
	packh2	.l1	a7, a2, a24
||	add	.d1	a24, a29, a2
||	dotp2	.m2	b26, b27, b10
||	add2	.d2x	b9, a8, b22
||	mpyhir	.m1	a9, a19, a15
||	pack2	.l2	b28, b10, b28
	packh2	.l1	a2, a28, a18
||	packh2	.l2	b0, b0, b13
||	dotp2	.m2	b26, b31, b9
||	pack2	.s1	a30, a18, a28
	add	.d2	b10, b18, b9
	add	.d2	b8, b18, b4
	packh2	.s2	b9, b30, b16
||	add	.d2	b10, b25, b30
	packh2	.l2	b4, b30, b30
||	pack2	.s1	a15, a2, a4
||	add2	.d2	b24, b13, b20
	add	.d2	b9, b19, b13
||	add2	.d1x	a4, b13, a22
	packh2	.l2	b13, b13, b13
	add2	.d2	b28, b13, b10
	add2	.d1x	a28, b13, a11
||	pack2	.l1	a20, a24, a6
	packh2	.s1	a20, a24, a13
||	packh2	.l2	b10, b30, b13
||	pack2	.s2	b10, b30, b28
	packh2	.l1x	a11, b30, a20
||	pack2	.s1x	a11, b30, a11
	packh2	.s2x	b1, a24, b11
||	pack2	.l2x	b1, a24, b8
||	spacku4	.s1	a13, a6, a6
	spacku4	.s1	a20, a11, a5
||	spacku4	.s2	b13, b28, b7
	packh2	.s2x	b22, a18, b22
||	pack2	.l2x	b22, a18, b12
||	packh2	.l1	a3, a18, a11
||	pack2	.s1	a3, a18, a30
	spacku4	.s2	b22, b12, b9
||	spacku4	.s1	a11, a30, a7
	spacku4	.s2	b11, b8, b8
||	stdw	.d1t1	a7:a6, *a27++[2]
	stdw	.d1t2	b9:b8, *a25++[2]
	packh2	.s1x	a22, b16, a22
||	pack2	.l1x	a22, b16, a13
||	packh2	.l2	b20, b16, b6
||	bdec	.s2	.Lfl_k_gx_0, b17
	pack2	.l2	b20, b16, b20
	spacku4	.s2	b6, b20, b6
	spacku4	.s1	a22, a13, a4
	stdw	.d1t1	a5:a4, *-a25[1]
	stdw	.d1t2	b7:b6, *-a27[1]
	b	.s2	.Ldone_k_gx_0
	nop	5

; k_gx_1: 112 instructions, 16 cycles per iteration (the units allow 15), 4 iterations overlap
;   k: k1 k2 ke kt1 kt2 kte ky2 pa pb pc qa qb
	.global	k_gx_1
	.section .text.k_gx_1,"ax",@progbits
	.align	5
k_gx_1:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-40, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	4, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	stw	.d2t1	a10, *+b15[3]
	stw	.d2t1	a11, *+b15[4]
	stw	.d2t1	a13, *+b15[5]
	stw	.d2t1	a15, *+b15[6]
	stw	.d2t2	b3, *+b15[7]
	stw	.d2t2	b11, *+b15[8]
	stw	.d2t2	b13, *+b15[9]
	ldw	.d1t1	*+a0[1], a1
	ldw	.d1t1	*+a0[2], a18
||	ldw	.d2t2	*+b1[0], b29
	ldw	.d1t1	*+a0[4], a31
||	ldw	.d2t2	*+b1[2], b31
	ldw	.d1t1	*+a0[5], a3
||	ldw	.d2t2	*+b1[3], b27
	ldw	.d1t1	*+a0[6], a21
||	ldw	.d2t2	*+b1[4], b25
	ldw	.d1t1	*+a0[7], a23
||	ldw	.d2t2	*+b1[5], b19
	ldw	.d1t1	*+a0[8], a25
||	ldw	.d2t2	*+b1[6], b21
	ldw	.d1t1	*+a0[9], a27
||	ldw	.d2t2	*+b1[11], b23
	ldw	.d1t1	*+a0[10], a29
||	ldw	.d2t2	*+b1[1], b1
||	[b0]	b	.s2	.Lflat_k_gx_1
	nop	4
	add	.l1x	-5, b2, a19
	nop	5
	ldndw	.d1t2	*a27++[1], b5:b4
||	nop
||	nop
||	nop
	nop	3
	ldndw	.d1t1	*a25++[1], a5:a4
	nop	1
	unpklu4	.l2	b5, b7
||	unpkhu4	.s1x	b5, a22
	shl	.s2	b7, 2, b8
	dotp2	.m2	b8, b29, b0
	dotp2	.m1x	a1, b8, a8
||	unpklu4	.l1	a5, a28
	unpkhu4	.l2	b4, b28
||	mpylir	.m1	a28, a21, a28
||	unpkhu4	.s2x	a5, b6
	unpklu4	.s2	b4, b16
||	dotp2	.m2	b8, b31, b11
	shl	.s2	b16, 2, b16
||	add	.l2	b0, b27, b9
	shl	.s2	b28, 2, b17
||	unpkhu4	.l2x	a4, b28
||	mpyhir	.m1	a28, a21, a2
	add	.d1	a8, a31, a8
||	mpyhir	.m2	b28, b21, b18
	add	.d2	b11, b19, b22
||	mpylir	.m2	b28, b21, b13
	ldndw	.d1t2	*a27++[1], b5:b4
||	packh2	.l1x	a8, b9, a20
	ldndw	.d1t1	*a23++[1], a7:a6
||	packh2	.l2	b22, b22, b26
||	pack2	.l1	a2, a28, a6
	mpylir	.m2	b6, b21, b30
	shl	.s1	a22, 2, a22
||	pack2	.s2	b18, b13, b18
||	add2	.d1x	a6, b26, a24
||	mpyhir	.m2	b6, b21, b5
	ldndw	.d1t1	*a25++[1], a5:a4
||	dotp2	.m2	b16, b31, b28
||	dotp2	.m1x	a18, b17, a15
	dotp2	.m1	a22, a1, a7
||	unpklu4	.l1	a4, a2
	unpklu4	.l2	b5, b7
||	unpkhu4	.s1x	b5, a22
||	dotp2	.m2x	b29, a22, b30
||	dotp2	.m1	a22, a18, a7
||	unpklu4	.l1	a7, a4
	shl	.s2	b7, 2, b8
||	mpyhir	.m1	a4, a21, a5
||	pack2	.l2	b5, b30, b7
	dotp2	.m2	b8, b29, b0
||	mpylir	.m1	a4, a21, a17
||	unpkhu4	.l1	a7, a0
	dotp2	.m2	b16, b29, b4
||	dotp2	.m1x	a1, b8, a8
||	add	.d1	a7, a31, a26
||	unpklu4	.l1	a5, a28
	dotp2	.m2	b16, b1, b30
||	add	.d2	b28, b19, b20
||	unpkhu4	.l2	b4, b28
||	add	.d1	a7, a3, a17
||	mpylir	.m1	a28, a21, a28
||	unpkhu4	.s2x	a5, b6
	unpklu4	.s2	b4, b16
||	add	.d1	a15, a3, a11
||	dotp2	.m2	b8, b31, b11
||	add	.d2	b30, b27, b8
||	packh2	.l1	a17, a17, a7
||	mpylir	.m1	a2, a21, a16
	shl	.s2	b16, 2, b16
||	dotp2	.m2	b17, b29, b26
||	add	.l2	b0, b27, b9
||	pack2	.l1	a5, a17, a5
||	mpyhir	.m1	a2, a21, a6
	shl	.s2	b28, 2, b17
||	dotp2	.m2	b17, b1, b11
||	packh2	.l1	a11, a11, a5
||	unpkhu4	.s1	a6, a11
||	add2	.d1x	a5, b26, a17
||	unpkhu4	.l2x	a4, b28
||	mpyhir	.m1	a28, a21, a2
	add	.d1	a8, a31, a8
||	packh2	.l1	a20, a17, a2
||	pack2	.s1	a20, a17, a13
||	mpylir	.m1	a0, a21, a2
||	mpyhir	.m2	b28, b21, b18
	add	.d2	b11, b19, b22
||	unpklu4	.l2x	a6, b28
||	mpyhir	.m1	a0, a21, a24
||	mpylir	.m2	b28, b21, b13
||	packh2	.l1	a20, a24, a24
||	pack2	.s1	a20, a24, a17
||	add2	.d1x	a7, b7, a9
	ldndw	.d1t2	*a27++[1], b5:b4
||	add	.d2	b26, b27, b24
||	packh2	.l1x	a8, b9, a20
||	spacku4	.s1	a2, a13, a8
	ldndw	.d1t1	*a23++[1], a7:a6
||	packh2	.l2	b22, b22, b26
||	pack2	.s1	a6, a16, a28
||	add2	.d2x	b18, a5, b22
||	pack2	.l1	a2, a28, a6
	add	.d2	b11, b25, b11
||	packh2	.l1x	a26, b8, a17
||	mpylir	.m1	a11, a21, a26
||	spacku4	.s1	a24, a17, a16
||	mpylir	.m2	b6, b21, b30
	add	.d2	b30, b25, b6
||	shl	.s1	a22, 2, a22
||	mpyhir	.m1	a11, a21, a13
||	pack2	.l1	a24, a2, a11
||	pack2	.s2	b18, b13, b18
||	add2	.d1x	a6, b26, a24
||	mpyhir	.m2	b6, b21, b5
	ldndw	.d1t1	*a25++[1], a5:a4
||	add	.d2	b4, b27, b11
||	dotp2	.m2	b16, b31, b28
||	dotp2	.m1x	a18, b17, a15
||	packh2	.s2	b11, b24, b24
||	add2	.l1	a11, a7, a11
	packh2	.l2	b6, b11, b3
||	dotp2	.m1	a22, a1, a7
||	mpylir	.m2	b28, b21, b0
||	unpklu4	.l1	a4, a2
	unpklu4	.l2	b5, b7
||	unpkhu4	.s1x	b5, a22
||	dotp2	.m2x	b29, a22, b30
||	dotp2	.m1	a22, a18, a7
||	unpklu4	.l1	a7, a4
	shl	.s2	b7, 2, b8
||	mpyhir	.m2	b28, b21, b16
||	pack2	.l1	a13, a26, a26
||	mpyhir	.m1	a4, a21, a5
||	pack2	.l2	b5, b30, b7
	packh2	.l2	b20, b20, b9
||	dotp2	.m2	b8, b29, b0
||	add2	.d1	a26, a5, a30
||	mpylir	.m1	a4, a21, a17
||	unpkhu4	.l1	a7, a0
||	pack2	.s1	a17, a9, a13
	dotp2	.m2	b16, b29, b4
||	dotp2	.m1x	a1, b8, a8
||	add	.d1	a7, a31, a26
||	add2	.l2x	b9, a28, b5
||	unpklu4	.l1	a5, a28
||	packh2	.s1	a17, a9, a10
	dotp2	.m2	b16, b1, b30
||	add	.d2	b28, b19, b20
||	unpkhu4	.l2	b4, b28
||	add	.d1	a7, a3, a17
||	packh2	.s1	a17, a11, a7
||	pack2	.l1	a17, a11, a11
||	mpylir	.m1	a28, a21, a28
||	unpkhu4	.s2x	a5, b6
.Lloop_k_gx_1:
	unpklu4	.s2	b4, b16
||	add	.d1	a15, a3, a11
||	dotp2	.m2	b8, b31, b11
||	add	.d2	b30, b27, b8
||	packh2	.l1	a17, a17, a7
||	pack2	.l2	b16, b0, b4
||	spacku4	.s1	a7, a11, a9
||	mpylir	.m1	a2, a21, a16
	shl	.s2	b16, 2, b16
||	dotp2	.m2	b17, b29, b26
||	add	.l2	b0, b27, b9
||	add2	.d2	b4, b9, b0
||	pack2	.l1	a5, a17, a5
||	stdw	.d1t1	a9:a8, *+a29[1]
||	mpyhir	.m1	a2, a21, a6
||	spacku4	.s1	a10, a13, a17
	shl	.s2	b28, 2, b17
||	dotp2	.m2	b17, b1, b11
||	packh2	.l1	a11, a11, a5
||	unpkhu4	.s1	a6, a11
||	add2	.d1x	a5, b26, a17
||	unpkhu4	.l2x	a4, b28
||	mpyhir	.m1	a28, a21, a2
||	stdw	.d2t1	a17:a16, *+b23[1]
	add	.d1	a8, a31, a8
||	packh2	.l1	a20, a17, a2
||	pack2	.s1	a20, a17, a13
||	mpylir	.m1	a0, a21, a2
||	mpyhir	.m2	b28, b21, b18
||	packh2	.s2	b24, b22, b22
||	pack2	.l2	b24, b22, b26
	add	.d2	b11, b19, b22
||	unpklu4	.l2x	a6, b28
||	mpyhir	.m1	a0, a21, a24
||	mpylir	.m2	b28, b21, b13
||	spacku4	.s2	b22, b26, b7
||	packh2	.l1	a20, a24, a24
||	pack2	.s1	a20, a24, a17
||	add2	.d1x	a7, b7, a9
	ldndw	.d1t2	*a27++[1], b5:b4
||	add	.d2	b26, b27, b24
||	packh2	.l1x	a8, b9, a20
||	packh2	.s2x	b24, a30, b26
||	pack2	.l2x	b24, a30, b9
||	spacku4	.s1	a2, a13, a8
	ldndw	.d1t1	*a23++[1], a7:a6
||	packh2	.l2	b22, b22, b26
||	spacku4	.s2	b26, b9, b9
||	pack2	.s1	a6, a16, a28
||	add2	.d2x	b18, a5, b22
||	pack2	.l1	a2, a28, a6
	add	.d2	b11, b25, b11
||	packh2	.l1x	a26, b8, a17
||	packh2	.l2	b3, b0, b8
||	pack2	.s2	b3, b0, b0
||	mpylir	.m1	a11, a21, a26
||	spacku4	.s1	a24, a17, a16
||	mpylir	.m2	b6, b21, b30
	add	.d2	b30, b25, b6
||	shl	.s1	a22, 2, a22
||	mpyhir	.m1	a11, a21, a13
||	pack2	.l1	a24, a2, a11
||	packh2	.l2	b3, b5, b30
||	pack2	.s2	b18, b13, b18
||	add2	.d1x	a6, b26, a24
||	mpyhir	.m2	b6, b21, b5
	ldndw	.d1t1	*a25++[1], a5:a4
||	add	.d2	b4, b27, b11
||	dotp2	.m2	b16, b31, b28
||	dotp2	.m1x	a18, b17, a15
||	packh2	.s2	b11, b24, b24
||	add2	.l1	a11, a7, a11
||	pack2	.l2	b3, b5, b3
	packh2	.l2	b6, b11, b3
||	dotp2	.m1	a22, a1, a7
||	mpylir	.m2	b28, b21, b0
||	unpklu4	.l1	a4, a2
||	spacku4	.s2	b30, b3, b6
||	bdec	.s1	.Lloop_k_gx_1, a19
	unpklu4	.l2	b5, b7
||	unpkhu4	.s1x	b5, a22
||	dotp2	.m2x	b29, a22, b30
||	dotp2	.m1	a22, a18, a7
||	spacku4	.s2	b8, b0, b8
||	unpklu4	.l1	a7, a4
||	stdw	.d2t2	b7:b6, *b23++[2]
	shl	.s2	b7, 2, b8
||	mpyhir	.m2	b28, b21, b16
||	pack2	.l1	a13, a26, a26
||	mpyhir	.m1	a4, a21, a5
||	stdw	.d1t2	b9:b8, *a29++[2]
||	pack2	.l2	b5, b30, b7
	packh2	.l2	b20, b20, b9
||	dotp2	.m2	b8, b29, b0
||	add2	.d1	a26, a5, a30
||	mpylir	.m1	a4, a21, a17
||	unpkhu4	.l1	a7, a0
||	pack2	.s1	a17, a9, a13
	dotp2	.m2	b16, b29, b4
||	dotp2	.m1x	a1, b8, a8
||	add	.d1	a7, a31, a26
||	add2	.l2x	b9, a28, b5
||	unpklu4	.l1	a5, a28
||	packh2	.s1	a17, a9, a10
	dotp2	.m2	b16, b1, b30
||	add	.d2	b28, b19, b20
||	unpkhu4	.l2	b4, b28
||	add	.d1	a7, a3, a17
||	packh2	.s1	a17, a11, a7
||	pack2	.l1	a17, a11, a11
||	mpylir	.m1	a28, a21, a28
||	unpkhu4	.s2x	a5, b6
; epilog
	unpklu4	.s2	b4, b16
||	add	.d1	a15, a3, a11
||	dotp2	.m2	b8, b31, b11
||	add	.d2	b30, b27, b8
||	packh2	.l1	a17, a17, a7
||	pack2	.l2	b16, b0, b4
||	spacku4	.s1	a7, a11, a9
||	mpylir	.m1	a2, a21, a16
	shl	.s2	b16, 2, b16
||	dotp2	.m2	b17, b29, b26
||	add	.l2	b0, b27, b9
||	add2	.d2	b4, b9, b0
||	pack2	.l1	a5, a17, a5
||	stdw	.d1t1	a9:a8, *+a29[1]
||	mpyhir	.m1	a2, a21, a6
||	spacku4	.s1	a10, a13, a17
	shl	.s2	b28, 2, b17
||	dotp2	.m2	b17, b1, b11
||	packh2	.l1	a11, a11, a5
||	unpkhu4	.s1	a6, a11
||	add2	.d1x	a5, b26, a17
||	unpkhu4	.l2x	a4, b28
||	mpyhir	.m1	a28, a21, a2
||	stdw	.d2t1	a17:a16, *+b23[1]
	add	.d1	a8, a31, a8
||	packh2	.l1	a20, a17, a2
||	pack2	.s1	a20, a17, a13
||	mpylir	.m1	a0, a21, a2
||	mpyhir	.m2	b28, b21, b18
||	packh2	.s2	b24, b22, b22
||	pack2	.l2	b24, b22, b26
	add	.d2	b11, b19, b22
||	unpklu4	.l2x	a6, b28
||	mpyhir	.m1	a0, a21, a24
||	mpylir	.m2	b28, b21, b13
||	spacku4	.s2	b22, b26, b7
||	packh2	.l1	a20, a24, a24
||	pack2	.s1	a20, a24, a17
||	add2	.d1x	a7, b7, a9
	add	.d2	b26, b27, b24
||	packh2	.l1x	a8, b9, a20
||	packh2	.s2x	b24, a30, b26
||	pack2	.l2x	b24, a30, b9
||	spacku4	.s1	a2, a13, a8
	ldndw	.d1t1	*a23++[1], a7:a6
||	packh2	.l2	b22, b22, b26
||	spacku4	.s2	b26, b9, b9
||	pack2	.s1	a6, a16, a28
||	add2	.d2x	b18, a5, b22
||	pack2	.l1	a2, a28, a6
	add	.d2	b11, b25, b11
||	packh2	.l1x	a26, b8, a17
||	packh2	.l2	b3, b0, b8
||	pack2	.s2	b3, b0, b0
||	mpylir	.m1	a11, a21, a26
||	spacku4	.s1	a24, a17, a16
||	mpylir	.m2	b6, b21, b30
	add	.d2	b30, b25, b6
||	shl	.s1	a22, 2, a22
||	mpyhir	.m1	a11, a21, a13
||	pack2	.l1	a24, a2, a11
||	packh2	.l2	b3, b5, b30
||	pack2	.s2	b18, b13, b18
||	add2	.d1x	a6, b26, a24
||	mpyhir	.m2	b6, b21, b5
	add	.d2	b4, b27, b11
||	dotp2	.m2	b16, b31, b28
||	dotp2	.m1x	a18, b17, a15
||	packh2	.s2	b11, b24, b24
||	add2	.l1	a11, a7, a11
||	pack2	.l2	b3, b5, b3
	packh2	.l2	b6, b11, b3
||	dotp2	.m1	a22, a1, a7
||	mpylir	.m2	b28, b21, b0
||	unpklu4	.l1	a4, a2
||	spacku4	.s2	b30, b3, b6
	dotp2	.m2x	b29, a22, b30
||	dotp2	.m1	a22, a18, a7
||	spacku4	.s2	b8, b0, b8
||	unpklu4	.l1	a7, a4
||	stdw	.d2t2	b7:b6, *b23++[2]
	mpyhir	.m2	b28, b21, b16
||	pack2	.l1	a13, a26, a26
||	mpyhir	.m1	a4, a21, a5
||	stdw	.d1t2	b9:b8, *a29++[2]
||	pack2	.l2	b5, b30, b7
	packh2	.l2	b20, b20, b9
||	add2	.d1	a26, a5, a30
||	mpylir	.m1	a4, a21, a17
||	unpkhu4	.l1	a7, a0
||	pack2	.s1	a17, a9, a13
	dotp2	.m2	b16, b29, b4
||	add	.d1	a7, a31, a26
||	add2	.l2x	b9, a28, b5
||	packh2	.s1	a17, a9, a10
	dotp2	.m2	b16, b1, b30
||	add	.d2	b28, b19, b20
||	add	.d1	a7, a3, a17
||	packh2	.s1	a17, a11, a7
||	pack2	.l1	a17, a11, a11
	add	.d1	a15, a3, a11
||	add	.d2	b30, b27, b8
||	packh2	.l1	a17, a17, a7
||	pack2	.l2	b16, b0, b4
||	spacku4	.s1	a7, a11, a9
||	mpylir	.m1	a2, a21, a16
	dotp2	.m2	b17, b29, b26
||	add2	.d2	b4, b9, b0
||	pack2	.l1	a5, a17, a5
||	stdw	.d1t1	a9:a8, *+a29[1]
||	mpyhir	.m1	a2, a21, a6
||	spacku4	.s1	a10, a13, a17
	dotp2	.m2	b17, b1, b11
||	packh2	.l1	a11, a11, a5
||	unpkhu4	.s1	a6, a11
||	add2	.d1x	a5, b26, a17
||	stdw	.d2t1	a17:a16, *+b23[1]
	packh2	.l1	a20, a17, a2
||	pack2	.s1	a20, a17, a13
||	mpylir	.m1	a0, a21, a2
||	packh2	.s2	b24, b22, b22
||	pack2	.l2	b24, b22, b26
	unpklu4	.l2x	a6, b28
||	mpyhir	.m1	a0, a21, a24
||	spacku4	.s2	b22, b26, b7
||	packh2	.l1	a20, a24, a24
||	pack2	.s1	a20, a24, a17
||	add2	.d1x	a7, b7, a9
	add	.d2	b26, b27, b24
||	packh2	.s2x	b24, a30, b26
||	pack2	.l2x	b24, a30, b9
||	spacku4	.s1	a2, a13, a8
	spacku4	.s2	b26, b9, b9
||	pack2	.s1	a6, a16, a28
||	add2	.d2x	b18, a5, b22
	add	.d2	b11, b25, b11
||	packh2	.l1x	a26, b8, a17
||	packh2	.l2	b3, b0, b8
||	pack2	.s2	b3, b0, b0
||	mpylir	.m1	a11, a21, a26
||	spacku4	.s1	a24, a17, a16
	add	.d2	b30, b25, b6
||	mpyhir	.m1	a11, a21, a13
||	pack2	.l1	a24, a2, a11
||	packh2	.l2	b3, b5, b30
	add	.d2	b4, b27, b11
||	packh2	.s2	b11, b24, b24
||	add2	.l1	a11, a7, a11
||	pack2	.l2	b3, b5, b3
	packh2	.l2	b6, b11, b3
||	mpylir	.m2	b28, b21, b0
||	spacku4	.s2	b30, b3, b6
	spacku4	.s2	b8, b0, b8
||	stdw	.d2t2	b7:b6, *b23++[2]
	mpyhir	.m2	b28, b21, b16
||	pack2	.l1	a13, a26, a26
||	stdw	.d1t2	b9:b8, *a29++[2]
	packh2	.l2	b20, b20, b9
||	add2	.d1	a26, a5, a30
||	pack2	.s1	a17, a9, a13
	add2	.l2x	b9, a28, b5
||	packh2	.s1	a17, a9, a10
	packh2	.s1	a17, a11, a7
||	pack2	.l1	a17, a11, a11
	pack2	.l2	b16, b0, b4
||	spacku4	.s1	a7, a11, a9
	add2	.d2	b4, b9, b0
||	stdw	.d1t1	a9:a8, *+a29[1]
||	spacku4	.s1	a10, a13, a17
	stdw	.d2t1	a17:a16, *+b23[1]
	packh2	.s2	b24, b22, b22
||	pack2	.l2	b24, b22, b26
	spacku4	.s2	b22, b26, b7
	packh2	.s2x	b24, a30, b26
||	pack2	.l2x	b24, a30, b9
	spacku4	.s2	b26, b9, b9
	packh2	.l2	b3, b0, b8
||	pack2	.s2	b3, b0, b0
	packh2	.l2	b3, b5, b30
	pack2	.l2	b3, b5, b3
	spacku4	.s2	b30, b3, b6
	spacku4	.s2	b8, b0, b8
||	stdw	.d2t2	b7:b6, *b23++[2]
	stdw	.d1t2	b9:b8, *a29++[2]
.Ldone_k_gx_1:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t1	*+b15[3], a10
	ldw	.d2t1	*+b15[4], a11
	ldw	.d2t1	*+b15[5], a13
	ldw	.d2t1	*+b15[6], a15
	ldw	.d2t2	*+b15[7], b3
	ldw	.d2t2	*+b15[8], b11
	ldw	.d2t2	*+b15[9], b13
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	40, b15
	nop	1
.Lflat_k_gx_1:		; n < 4
	add	.l1x	-2, b2, a19
.Lfl_k_gx_1:
	nop	5
	ldndw	.d1t2	*a27++[1], b5:b4
	nop	3
	ldndw	.d1t1	*a25++[1], a5:a4
	nop	1
	unpklu4	.l2	b5, b7
||	unpkhu4	.s1x	b5, a22
	shl	.s2	b7, 2, b8
	dotp2	.m2	b8, b29, b0
	dotp2	.m1x	a1, b8, a8
||	unpklu4	.l1	a5, a28
	unpkhu4	.l2	b4, b28
||	mpylir	.m1	a28, a21, a28
||	unpkhu4	.s2x	a5, b6
	unpklu4	.s2	b4, b16
||	dotp2	.m2	b8, b31, b11
	shl	.s2	b16, 2, b16
||	add	.l2	b0, b27, b9
	shl	.s2	b28, 2, b17
||	unpkhu4	.l2x	a4, b28
||	mpyhir	.m1	a28, a21, a2
	add	.d1	a8, a31, a8
||	mpyhir	.m2	b28, b21, b18
	add	.d2	b11, b19, b22
||	mpylir	.m2	b28, b21, b13
	packh2	.l1x	a8, b9, a20
	ldndw	.d1t1	*a23++[1], a7:a6
||	packh2	.l2	b22, b22, b26
||	pack2	.l1	a2, a28, a6
	mpylir	.m2	b6, b21, b30
	shl	.s1	a22, 2, a22
||	pack2	.s2	b18, b13, b18
||	add2	.d1x	a6, b26, a24
||	mpyhir	.m2	b6, b21, b5
	dotp2	.m2	b16, b31, b28
||	dotp2	.m1x	a18, b17, a15
	dotp2	.m1	a22, a1, a7
||	unpklu4	.l1	a4, a2
	dotp2	.m2x	b29, a22, b30
||	dotp2	.m1	a22, a18, a7
||	unpklu4	.l1	a7, a4
	mpyhir	.m1	a4, a21, a5
||	pack2	.l2	b5, b30, b7
	mpylir	.m1	a4, a21, a17
||	unpkhu4	.l1	a7, a0
	dotp2	.m2	b16, b29, b4
||	add	.d1	a7, a31, a26
	dotp2	.m2	b16, b1, b30
||	add	.d2	b28, b19, b20
||	add	.d1	a7, a3, a17
	add	.d1	a15, a3, a11
||	add	.d2	b30, b27, b8
||	packh2	.l1	a17, a17, a7
||	mpylir	.m1	a2, a21, a16
	dotp2	.m2	b17, b29, b26
||	pack2	.l1	a5, a17, a5
||	mpyhir	.m1	a2, a21, a6
	dotp2	.m2	b17, b1, b11
||	packh2	.l1	a11, a11, a5
||	unpkhu4	.s1	a6, a11
||	add2	.d1x	a5, b26, a17
	packh2	.l1	a20, a17, a2
||	pack2	.s1	a20, a17, a13
||	mpylir	.m1	a0, a21, a2
	unpklu4	.l2x	a6, b28
||	mpyhir	.m1	a0, a21, a24
||	packh2	.l1	a20, a24, a24
||	pack2	.s1	a20, a24, a17
||	add2	.d1x	a7, b7, a9
	add	.d2	b26, b27, b24
||	spacku4	.s1	a2, a13, a8
	pack2	.s1	a6, a16, a28
||	add2	.d2x	b18, a5, b22
	add	.d2	b11, b25, b11
||	packh2	.l1x	a26, b8, a17
||	mpylir	.m1	a11, a21, a26
||	spacku4	.s1	a24, a17, a16
	add	.d2	b30, b25, b6
||	mpyhir	.m1	a11, a21, a13
||	pack2	.l1	a24, a2, a11
	add	.d2	b4, b27, b11
||	packh2	.s2	b11, b24, b24
||	add2	.l1	a11, a7, a11
	packh2	.l2	b6, b11, b3
||	mpylir	.m2	b28, b21, b0
	nop	1
	mpyhir	.m2	b28, b21, b16
||	pack2	.l1	a13, a26, a26
	packh2	.l2	b20, b20, b9
||	add2	.d1	a26, a5, a30
||	pack2	.s1	a17, a9, a13
	add2	.l2x	b9, a28, b5
||	packh2	.s1	a17, a9, a10
	packh2	.s1	a17, a11, a7
||	pack2	.l1	a17, a11, a11
	pack2	.l2	b16, b0, b4
||	spacku4	.s1	a7, a11, a9
	add2	.d2	b4, b9, b0
||	stdw	.d1t1	a9:a8, *+a29[1]
||	spacku4	.s1	a10, a13, a17
	stdw	.d2t1	a17:a16, *+b23[1]
	packh2	.s2	b24, b22, b22
||	pack2	.l2	b24, b22, b26
	spacku4	.s2	b22, b26, b7
	packh2	.s2x	b24, a30, b26
||	pack2	.l2x	b24, a30, b9
	spacku4	.s2	b26, b9, b9
	packh2	.l2	b3, b0, b8
||	pack2	.s2	b3, b0, b0
||	bdec	.s1	.Lfl_k_gx_1, a19
	packh2	.l2	b3, b5, b30
	pack2	.l2	b3, b5, b3
	spacku4	.s2	b30, b3, b6
	spacku4	.s2	b8, b0, b8
||	stdw	.d2t2	b7:b6, *b23++[2]
	stdw	.d1t2	b9:b8, *a29++[2]
	b	.s2	.Ldone_k_gx_1
	nop	5

; k_gx_2: 112 instructions, 15 cycles per iteration (the units allow 15), 5 iterations overlap
;   k: k1 k2 ke kt1 kt2 kte ky2 pa pb pc qa qb
	.global	k_gx_2
	.section .text.k_gx_2,"ax",@progbits
	.align	5
k_gx_2:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-48, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	5, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	stw	.d2t1	a10, *+b15[3]
	stw	.d2t1	a11, *+b15[4]
	stw	.d2t1	a13, *+b15[5]
	stw	.d2t1	a15, *+b15[6]
	stw	.d2t2	b3, *+b15[7]
	stw	.d2t2	b10, *+b15[8]
	stw	.d2t2	b11, *+b15[9]
	stw	.d2t2	b12, *+b15[10]
	stw	.d2t2	b13, *+b15[11]
	ldw	.d1t1	*+a0[0], a16
	ldw	.d1t1	*+a0[1], a1
||	ldw	.d2t2	*+b1[0], b27
	ldw	.d1t1	*+a0[3], a31
||	ldw	.d2t2	*+b1[1], b29
	ldw	.d1t1	*+a0[4], a29
||	ldw	.d2t2	*+b1[2], b31
	ldw	.d1t1	*+a0[6], a19
||	ldw	.d2t2	*+b1[3], b25
	ldw	.d1t1	*+a0[7], a21
||	ldw	.d2t2	*+b1[4], b18
	ldw	.d1t1	*+a0[8], a23
||	ldw	.d2t2	*+b1[5], b19
	ldw	.d1t1	*+a0[10], a25
||	ldw	.d2t2	*+b1[6], b21
	ldw	.d1t1	*+a0[11], a27
||	ldw	.d2t2	*+b1[9], b23
||	[b0]	b	.s2	.Lflat_k_gx_2
	nop	4
	add	.l2	-6, b2, b17
	nop	6
	ldndw	.d2t1	*b23++[1], a7:a6
||	nop
||	nop
	nop	3
	ldndw	.d1t2	*a23++[1], b5:b4
	unpklu4	.s1	a6, a26
	nop	2
	unpkhu4	.s1	a6, a6
	shl	.s1	a26, 2, a4
||	unpkhu4	.l2x	a7, b3
||	unpkhu4	.l1x	b4, a26
	shl	.s1	a6, 2, a17
||	unpklu4	.s2x	a7, b6
	unpklu4	.l1x	b4, a0
	ldndw	.d1t1	*a21++[1], a9:a8
||	dotp2	.m2x	b31, a17, b13
||	unpklu4	.s2	b5, b4
	nop	1
	dotp2	.m2x	b31, a4, b26
	ldndw	.d2t1	*b23++[1], a7:a6
||	mpylir	.m1	a0, a19, a30
	nop	1
	add	.d2	b13, b19, b11
||	mpylir	.m1	a26, a19, a11
	unpklu4	.l2x	a8, b0
||	unpkhu4	.l1	a8, a0
||	mpyhir	.m1	a0, a19, a2
||	mpyhir	.m2	b4, b21, b24
	ldndw	.d1t2	*a23++[1], b5:b4
||	shl	.s2	b6, 2, b8
||	mpyhir	.m1	a26, a19, a30
||	mpylir	.m2	b4, b21, b5
	unpklu4	.s1	a6, a26
||	dotp2	.m1	a4, a16, a5
||	unpkhu4	.l1	a9, a8
	dotp2	.m1	a4, a1, a0
||	dotp2	.m2	b8, b31, b28
||	unpklu4	.l1	a9, a9
	dotp2	.m1	a17, a16, a28
||	packh2	.s2	b11, b11, b9
||	mpyhir	.m2	b0, b21, b12
||	pack2	.l1	a2, a30, a2
||	unpkhu4	.l2	b5, b11
	add	.d2	b26, b19, b0
||	unpkhu4	.s1	a6, a6
||	mpylir	.m2	b0, b21, b11
||	mpyhir	.m1	a0, a19, a15
||	pack2	.l1	a30, a11, a30
||	pack2	.s2	b24, b5, b24
	shl	.s1	a26, 2, a4
||	dotp2	.m2	b8, b27, b30
||	unpkhu4	.l2x	a7, b3
||	shl	.s2	b3, 2, b26
||	mpylir	.m1	a0, a19, a10
||	unpkhu4	.l1x	b4, a26
	packh2	.l2	b0, b0, b7
||	shl	.s1	a6, 2, a17
||	dotp2	.m1	a17, a1, a24
||	unpklu4	.s2x	a7, b6
||	mpylir	.m2	b11, b21, b10
	add	.d1	a0, a29, a7
||	add	.d2	b28, b19, b0
||	unpklu4	.l1x	b4, a0
||	mpyhir	.m2	b11, b21, b28
	ldndw	.d1t1	*a21++[1], a9:a8
||	dotp2	.m2x	b31, a17, b13
||	pack2	.l2	b12, b11, b11
||	mpylir	.m1	a8, a19, a18
||	unpklu4	.s2	b5, b4
	add	.d1	a28, a31, a28
||	dotp2	.m2	b8, b29, b10
||	add2	.d2	b11, b7, b1
||	pack2	.l1	a15, a10, a8
||	mpyhir	.m1	a8, a19, a30
	add	.d1	a5, a31, a2
||	dotp2	.m2x	b31, a4, b26
||	add	.l2	b30, b25, b30
||	mpylir	.m1	a9, a19, a2
||	add2	.l1x	a2, b7, a20
	ldndw	.d2t1	*b23++[1], a7:a6
||	dotp2	.m2	b26, b29, b8
||	mpylir	.m1	a0, a19, a30
||	add2	.d1x	a30, b9, a3
	packh2	.l1	a7, a2, a24
||	add	.d1	a24, a29, a2
||	dotp2	.m2	b26, b27, b10
||	add2	.d2x	b9, a8, b22
||	mpyhir	.m1	a9, a19, a15
||	pack2	.l2	b28, b10, b28
	add	.d2	b13, b19, b11
||	packh2	.l1	a2, a28, a18
||	packh2	.l2	b0, b0, b13
||	dotp2	.m2	b26, b31, b9
||	pack2	.s1	a30, a18, a28
||	mpylir	.m1	a26, a19, a11
	add	.d2	b10, b18, b9
||	unpklu4	.l2x	a8, b0
||	unpkhu4	.l1	a8, a0
||	mpyhir	.m1	a0, a19, a2
||	mpyhir	.m2	b4, b21, b24
	ldndw	.d1t2	*a23++[1], b5:b4
||	shl	.s2	b6, 2, b8
||	add	.d2	b8, b18, b4
||	mpyhir	.m1	a26, a19, a30
||	mpylir	.m2	b4, b21, b5
	unpklu4	.s1	a6, a26
||	dotp2	.m1	a4, a16, a5
||	packh2	.s2	b9, b30, b16
||	add	.d2	b10, b25, b30
||	unpkhu4	.l1	a9, a8
	dotp2	.m1	a4, a1, a0
||	dotp2	.m2	b8, b31, b28
||	packh2	.l2	b4, b30, b30
||	unpklu4	.l1	a9, a9
||	pack2	.s1	a15, a2, a4
||	add2	.d2	b24, b13, b20
	dotp2	.m1	a17, a16, a28
||	packh2	.s2	b11, b11, b9
||	add	.d2	b9, b19, b13
||	mpyhir	.m2	b0, b21, b12
||	add2	.d1x	a4, b13, a22
||	pack2	.l1	a2, a30, a2
||	unpkhu4	.l2	b5, b11
	add	.d2	b26, b19, b0
||	unpkhu4	.s1	a6, a6
||	packh2	.l2	b13, b13, b13
||	mpylir	.m2	b0, b21, b11
||	mpyhir	.m1	a0, a19, a15
||	pack2	.l1	a30, a11, a30
||	pack2	.s2	b24, b5, b24
	shl	.s1	a26, 2, a4
||	dotp2	.m2	b8, b27, b30
||	unpkhu4	.l2x	a7, b3
||	shl	.s2	b3, 2, b26
||	mpylir	.m1	a0, a19, a10
||	unpkhu4	.l1x	b4, a26
||	add2	.d2	b28, b13, b10
	packh2	.l2	b0, b0, b7
||	shl	.s1	a6, 2, a17
||	dotp2	.m1	a17, a1, a24
||	unpklu4	.s2x	a7, b6
||	add2	.d1x	a28, b13, a11
||	packh2	.l1	a20, a24, a6
||	mpylir	.m2	b11, b21, b10
	add	.d1	a0, a29, a7
||	add	.d2	b28, b19, b0
||	unpklu4	.l1x	b4, a0
||	pack2	.s1	a20, a24, a13
||	mpyhir	.m2	b11, b21, b28
||	pack2	.l2	b10, b30, b13
||	packh2	.s2	b10, b30, b28
	ldndw	.d1t1	*a21++[1], a9:a8
||	dotp2	.m2x	b31, a17, b13
||	pack2	.l2	b12, b11, b11
||	mpylir	.m1	a8, a19, a18
||	pack2	.l1x	a11, b30, a20
||	packh2	.s1x	a11, b30, a11
||	unpklu4	.s2	b5, b4
	add	.d1	a28, a31, a28
||	dotp2	.m2	b8, b29, b10
||	add2	.d2	b11, b7, b1
||	pack2	.s2x	b1, a24, b11
||	packh2	.l2x	b1, a24, b8
||	pack2	.l1	a15, a10, a8
||	mpyhir	.m1	a8, a19, a30
||	spacku4	.s1	a13, a6, a6
	add	.d1	a5, a31, a2
||	dotp2	.m2x	b31, a4, b26
||	add	.l2	b30, b25, b30
||	mpylir	.m1	a9, a19, a2
||	spacku4	.s1	a20, a11, a5
||	add2	.l1x	a2, b7, a20
||	spacku4	.s2	b13, b28, b7
	ldndw	.d2t1	*b23++[1], a7:a6
||	dotp2	.m2	b26, b29, b8
||	pack2	.s2x	b22, a18, b22
||	packh2	.l2x	b22, a18, b12
||	mpylir	.m1	a0, a19, a30
||	add2	.d1x	a30, b9, a3
||	pack2	.l1	a3, a18, a11
||	packh2	.s1	a3, a18, a30
	packh2	.l1	a7, a2, a24
||	add	.d1	a24, a29, a2
||	dotp2	.m2	b26, b27, b10
||	add2	.d2x	b9, a8, b22
||	spacku4	.s2	b22, b12, b9
||	mpyhir	.m1	a9, a19, a15
||	spacku4	.s1	a11, a30, a7
||	pack2	.l2	b28, b10, b28
	add	.d2	b13, b19, b11
||	packh2	.l1	a2, a28, a18
||	packh2	.l2	b0, b0, b13
||	dotp2	.m2	b26, b31, b9
||	spacku4	.s2	b11, b8, b8
||	pack2	.s1	a30, a18, a28
||	mpylir	.m1	a26, a19, a11
||	stdw	.d1t1	a7:a6, *a27++[2]
	add	.d2	b10, b18, b9
||	unpklu4	.l2x	a8, b0
||	unpkhu4	.l1	a8, a0
||	stdw	.d1t2	b9:b8, *a25++[2]
||	mpyhir	.m1	a0, a19, a2
||	mpyhir	.m2	b4, b21, b24
	ldndw	.d1t2	*a23++[1], b5:b4
||	shl	.s2	b6, 2, b8
||	add	.d2	b8, b18, b4
||	pack2	.s1x	a22, b16, a22
||	packh2	.l1x	a22, b16, a13
||	mpyhir	.m1	a26, a19, a30
||	mpylir	.m2	b4, b21, b5
||	pack2	.l2	b20, b16, b6
	unpklu4	.s1	a6, a26
||	dotp2	.m1	a4, a16, a5
||	packh2	.s2	b9, b30, b16
||	add	.d2	b10, b25, b30
||	unpkhu4	.l1	a9, a8
||	packh2	.l2	b20, b16, b20
	dotp2	.m1	a4, a1, a0
||	dotp2	.m2	b8, b31, b28
||	packh2	.l2	b4, b30, b30
||	unpklu4	.l1	a9, a9
||	pack2	.s1	a15, a2, a4
||	add2	.d2	b24, b13, b20
||	spacku4	.s2	b6, b20, b6
	dotp2	.m1	a17, a16, a28
||	packh2	.s2	b11, b11, b9
||	add	.d2	b9, b19, b13
||	mpyhir	.m2	b0, b21, b12
||	add2	.d1x	a4, b13, a22
||	spacku4	.s1	a22, a13, a4
||	pack2	.l1	a2, a30, a2
||	unpkhu4	.l2	b5, b11
	add	.d2	b26, b19, b0
||	unpkhu4	.s1	a6, a6
||	packh2	.l2	b13, b13, b13
||	mpylir	.m2	b0, b21, b11
||	mpyhir	.m1	a0, a19, a15
||	stdw	.d1t1	a5:a4, *-a25[1]
||	pack2	.l1	a30, a11, a30
||	pack2	.s2	b24, b5, b24
.Lloop_k_gx_2:
	shl	.s1	a26, 2, a4
||	dotp2	.m2	b8, b27, b30
||	unpkhu4	.l2x	a7, b3
||	shl	.s2	b3, 2, b26
||	mpylir	.m1	a0, a19, a10
||	unpkhu4	.l1x	b4, a26
||	add2	.d2	b28, b13, b10
||	stdw	.d1t2	b7:b6, *-a27[1]
	packh2	.l2	b0, b0, b7
||	shl	.s1	a6, 2, a17
||	dotp2	.m1	a17, a1, a24
||	unpklu4	.s2x	a7, b6
||	add2	.d1x	a28, b13, a11
||	packh2	.l1	a20, a24, a6
||	mpylir	.m2	b11, b21, b10
	add	.d1	a0, a29, a7
||	add	.d2	b28, b19, b0
||	unpklu4	.l1x	b4, a0
||	pack2	.s1	a20, a24, a13
||	mpyhir	.m2	b11, b21, b28
||	pack2	.l2	b10, b30, b13
||	packh2	.s2	b10, b30, b28
	ldndw	.d1t1	*a21++[1], a9:a8
||	dotp2	.m2x	b31, a17, b13
||	pack2	.l2	b12, b11, b11
||	mpylir	.m1	a8, a19, a18
||	pack2	.l1x	a11, b30, a20
||	packh2	.s1x	a11, b30, a11
||	unpklu4	.s2	b5, b4
	add	.d1	a28, a31, a28
||	dotp2	.m2	b8, b29, b10
||	add2	.d2	b11, b7, b1
||	pack2	.s2x	b1, a24, b11
||	packh2	.l2x	b1, a24, b8
||	pack2	.l1	a15, a10, a8
||	mpyhir	.m1	a8, a19, a30
||	spacku4	.s1	a13, a6, a6
	add	.d1	a5, a31, a2
||	dotp2	.m2x	b31, a4, b26
||	add	.l2	b30, b25, b30
||	mpylir	.m1	a9, a19, a2
||	spacku4	.s1	a20, a11, a5
||	add2	.l1x	a2, b7, a20
||	spacku4	.s2	b13, b28, b7
	ldndw	.d2t1	*b23++[1], a7:a6
||	dotp2	.m2	b26, b29, b8
||	pack2	.s2x	b22, a18, b22
||	packh2	.l2x	b22, a18, b12
||	mpylir	.m1	a0, a19, a30
||	add2	.d1x	a30, b9, a3
||	pack2	.l1	a3, a18, a11
||	packh2	.s1	a3, a18, a30
	packh2	.l1	a7, a2, a24
||	add	.d1	a24, a29, a2
||	dotp2	.m2	b26, b27, b10
||	add2	.d2x	b9, a8, b22
||	spacku4	.s2	b22, b12, b9
||	mpyhir	.m1	a9, a19, a15
||	spacku4	.s1	a11, a30, a7
||	pack2	.l2	b28, b10, b28
	add	.d2	b13, b19, b11
||	packh2	.l1	a2, a28, a18
||	packh2	.l2	b0, b0, b13
||	dotp2	.m2	b26, b31, b9
||	spacku4	.s2	b11, b8, b8
||	pack2	.s1	a30, a18, a28
||	mpylir	.m1	a26, a19, a11
||	stdw	.d1t1	a7:a6, *a27++[2]
	add	.d2	b10, b18, b9
||	unpklu4	.l2x	a8, b0
||	unpkhu4	.l1	a8, a0
||	stdw	.d1t2	b9:b8, *a25++[2]
||	mpyhir	.m1	a0, a19, a2
||	mpyhir	.m2	b4, b21, b24
||	bdec	.s2	.Lloop_k_gx_2, b17
	ldndw	.d1t2	*a23++[1], b5:b4
||	shl	.s2	b6, 2, b8
||	add	.d2	b8, b18, b4
||	pack2	.s1x	a22, b16, a22
||	packh2	.l1x	a22, b16, a13
||	mpyhir	.m1	a26, a19, a30
||	mpylir	.m2	b4, b21, b5
||	pack2	.l2	b20, b16, b6
	unpklu4	.s1	a6, a26
||	dotp2	.m1	a4, a16, a5
||	packh2	.s2	b9, b30, b16
||	add	.d2	b10, b25, b30
||	unpkhu4	.l1	a9, a8
||	packh2	.l2	b20, b16, b20
	dotp2	.m1	a4, a1, a0
||	dotp2	.m2	b8, b31, b28
||	packh2	.l2	b4, b30, b30
||	unpklu4	.l1	a9, a9
||	pack2	.s1	a15, a2, a4
||	add2	.d2	b24, b13, b20
||	spacku4	.s2	b6, b20, b6
	dotp2	.m1	a17, a16, a28
||	packh2	.s2	b11, b11, b9
||	add	.d2	b9, b19, b13
||	mpyhir	.m2	b0, b21, b12
||	add2	.d1x	a4, b13, a22
||	spacku4	.s1	a22, a13, a4
||	pack2	.l1	a2, a30, a2
||	unpkhu4	.l2	b5, b11
	add	.d2	b26, b19, b0
||	unpkhu4	.s1	a6, a6
||	packh2	.l2	b13, b13, b13
||	mpylir	.m2	b0, b21, b11
||	mpyhir	.m1	a0, a19, a15
||	stdw	.d1t1	a5:a4, *-a25[1]
||	pack2	.l1	a30, a11, a30
||	pack2	.s2	b24, b5, b24
; epilog
	shl	.s1	a26, 2, a4
||	dotp2	.m2	b8, b27, b30
||	unpkhu4	.l2x	a7, b3
||	shl	.s2	b3, 2, b26
||	mpylir	.m1	a0, a19, a10
||	unpkhu4	.l1x	b4, a26
||	add2	.d2	b28, b13, b10
||	stdw	.d1t2	b7:b6, *-a27[1]
	packh2	.l2	b0, b0, b7
||	shl	.s1	a6, 2, a17
||	dotp2	.m1	a17, a1, a24
||	unpklu4	.s2x	a7, b6
||	add2	.d1x	a28, b13, a11
||	packh2	.l1	a20, a24, a6
||	mpylir	.m2	b11, b21, b10
	add	.d1	a0, a29, a7
||	add	.d2	b28, b19, b0
||	unpklu4	.l1x	b4, a0
||	pack2	.s1	a20, a24, a13
||	mpyhir	.m2	b11, b21, b28
||	pack2	.l2	b10, b30, b13
||	packh2	.s2	b10, b30, b28
	ldndw	.d1t1	*a21++[1], a9:a8
||	dotp2	.m2x	b31, a17, b13
||	pack2	.l2	b12, b11, b11
||	mpylir	.m1	a8, a19, a18
||	pack2	.l1x	a11, b30, a20
||	packh2	.s1x	a11, b30, a11
||	unpklu4	.s2	b5, b4
	add	.d1	a28, a31, a28
||	dotp2	.m2	b8, b29, b10
||	add2	.d2	b11, b7, b1
||	pack2	.s2x	b1, a24, b11
||	packh2	.l2x	b1, a24, b8
||	pack2	.l1	a15, a10, a8
||	mpyhir	.m1	a8, a19, a30
||	spacku4	.s1	a13, a6, a6
	add	.d1	a5, a31, a2
||	dotp2	.m2x	b31, a4, b26
||	add	.l2	b30, b25, b30
||	mpylir	.m1	a9, a19, a2
||	spacku4	.s1	a20, a11, a5
||	add2	.l1x	a2, b7, a20
||	spacku4	.s2	b13, b28, b7
	dotp2	.m2	b26, b29, b8
||	pack2	.s2x	b22, a18, b22
||	packh2	.l2x	b22, a18, b12
||	mpylir	.m1	a0, a19, a30
||	add2	.d1x	a30, b9, a3
||	pack2	.l1	a3, a18, a11
||	packh2	.s1	a3, a18, a30
	packh2	.l1	a7, a2, a24
||	add	.d1	a24, a29, a2
||	dotp2	.m2	b26, b27, b10
||	add2	.d2x	b9, a8, b22
||	spacku4	.s2	b22, b12, b9
||	mpyhir	.m1	a9, a19, a15
||	spacku4	.s1	a11, a30, a7
||	pack2	.l2	b28, b10, b28
	add	.d2	b13, b19, b11
||	packh2	.l1	a2, a28, a18
||	packh2	.l2	b0, b0, b13
||	dotp2	.m2	b26, b31, b9
||	spacku4	.s2	b11, b8, b8
||	pack2	.s1	a30, a18, a28
||	mpylir	.m1	a26, a19, a11
||	stdw	.d1t1	a7:a6, *a27++[2]
	add	.d2	b10, b18, b9
||	unpklu4	.l2x	a8, b0
||	unpkhu4	.l1	a8, a0
||	stdw	.d1t2	b9:b8, *a25++[2]
||	mpyhir	.m1	a0, a19, a2
||	mpyhir	.m2	b4, b21, b24
	shl	.s2	b6, 2, b8
||	add	.d2	b8, b18, b4
||	pack2	.s1x	a22, b16, a22
||	packh2	.l1x	a22, b16, a13
||	mpyhir	.m1	a26, a19, a30
||	mpylir	.m2	b4, b21, b5
||	pack2	.l2	b20, b16, b6
	dotp2	.m1	a4, a16, a5
||	packh2	.s2	b9, b30, b16
||	add	.d2	b10, b25, b30
||	unpkhu4	.l1	a9, a8
||	packh2	.l2	b20, b16, b20
	dotp2	.m1	a4, a1, a0
||	dotp2	.m2	b8, b31, b28
||	packh2	.l2	b4, b30, b30
||	unpklu4	.l1	a9, a9
||	pack2	.s1	a15, a2, a4
||	add2	.d2	b24, b13, b20
||	spacku4	.s2	b6, b20, b6
	dotp2	.m1	a17, a16, a28
||	packh2	.s2	b11, b11, b9
||	add	.d2	b9, b19, b13
||	mpyhir	.m2	b0, b21, b12
||	add2	.d1x	a4, b13, a22
||	spacku4	.s1	a22, a13, a4
||	pack2	.l1	a2, a30, a2
||	unpkhu4	.l2	b5, b11
	add	.d2	b26, b19, b0
||	packh2	.l2	b13, b13, b13
||	mpylir	.m2	b0, b21, b11
||	mpyhir	.m1	a0, a19, a15
||	stdw	.d1t1	a5:a4, *-a25[1]
||	pack2	.l1	a30, a11, a30
||	pack2	.s2	b24, b5, b24
	dotp2	.m2	b8, b27, b30
||	shl	.s2	b3, 2, b26
||	mpylir	.m1	a0, a19, a10
||	add2	.d2	b28, b13, b10
||	stdw	.d1t2	b7:b6, *-a27[1]
	packh2	.l2	b0, b0, b7
||	dotp2	.m1	a17, a1, a24
||	add2	.d1x	a28, b13, a11
||	packh2	.l1	a20, a24, a6
||	mpylir	.m2	b11, b21, b10
	add	.d1	a0, a29, a7
||	add	.d2	b28, b19, b0
||	pack2	.s1	a20, a24, a13
||	mpyhir	.m2	b11, b21, b28
||	pack2	.l2	b10, b30, b13
||	packh2	.s2	b10, b30, b28
	pack2	.l2	b12, b11, b11
||	mpylir	.m1	a8, a19, a18
||	pack2	.l1x	a11, b30, a20
||	packh2	.s1x	a11, b30, a11
	add	.d1	a28, a31, a28
||	dotp2	.m2	b8, b29, b10
||	add2	.d2	b11, b7, b1
||	pack2	.s2x	b1, a24, b11
||	packh2	.l2x	b1, a24, b8
||	pack2	.l1	a15, a10, a8
||	mpyhir	.m1	a8, a19, a30
||	spacku4	.s1	a13, a6, a6
	add	.d1	a5, a31, a2
||	add	.l2	b30, b25, b30
||	mpylir	.m1	a9, a19, a2
||	spacku4	.s1	a20, a11, a5
||	add2	.l1x	a2, b7, a20
||	spacku4	.s2	b13, b28, b7
	dotp2	.m2	b26, b29, b8
||	pack2	.s2x	b22, a18, b22
||	packh2	.l2x	b22, a18, b12
||	add2	.d1x	a30, b9, a3
||	pack2	.l1	a3, a18, a11
||	packh2	.s1	a3, a18, a30
	packh2	.l1	a7, a2, a24
||	add	.d1	a24, a29, a2
||	dotp2	.m2	b26, b27, b10
||	add2	.d2x	b9, a8, b22
||	spacku4	.s2	b22, b12, b9
||	mpyhir	.m1	a9, a19, a15
||	spacku4	.s1	a11, a30, a7
||	pack2	.l2	b28, b10, b28
	packh2	.l1	a2, a28, a18
||	packh2	.l2	b0, b0, b13
||	dotp2	.m2	b26, b31, b9
||	spacku4	.s2	b11, b8, b8
||	pack2	.s1	a30, a18, a28
||	stdw	.d1t1	a7:a6, *a27++[2]
	add	.d2	b10, b18, b9
||	stdw	.d1t2	b9:b8, *a25++[2]
	add	.d2	b8, b18, b4
||	pack2	.s1x	a22, b16, a22
||	packh2	.l1x	a22, b16, a13
||	pack2	.l2	b20, b16, b6
	packh2	.s2	b9, b30, b16
||	add	.d2	b10, b25, b30
||	packh2	.l2	b20, b16, b20
	packh2	.l2	b4, b30, b30
||	pack2	.s1	a15, a2, a4
||	add2	.d2	b24, b13, b20
||	spacku4	.s2	b6, b20, b6
	add	.d2	b9, b19, b13
||	add2	.d1x	a4, b13, a22
||	spacku4	.s1	a22, a13, a4
	packh2	.l2	b13, b13, b13
||	stdw	.d1t1	a5:a4, *-a25[1]
	add2	.d2	b28, b13, b10
||	stdw	.d1t2	b7:b6, *-a27[1]
	add2	.d1x	a28, b13, a11
||	packh2	.l1	a20, a24, a6
	pack2	.s1	a20, a24, a13
||	pack2	.l2	b10, b30, b13
||	packh2	.s2	b10, b30, b28
	pack2	.l1x	a11, b30, a20
||	packh2	.s1x	a11, b30, a11
	pack2	.s2x	b1, a24, b11
||	packh2	.l2x	b1, a24, b8
||	spacku4	.s1	a13, a6, a6
	spacku4	.s1	a20, a11, a5
||	spacku4	.s2	b13, b28, b7
	pack2	.s2x	b22, a18, b22
||	packh2	.l2x	b22, a18, b12
||	pack2	.l1	a3, a18, a11
||	packh2	.s1	a3, a18, a30
	spacku4	.s2	b22, b12, b9
||	spacku4	.s1	a11, a30, a7
	spacku4	.s2	b11, b8, b8
||	stdw	.d1t1	a7:a6, *a27++[2]
	stdw	.d1t2	b9:b8, *a25++[2]
	pack2	.s1x	a22, b16, a22
||	packh2	.l1x	a22, b16, a13
||	pack2	.l2	b20, b16, b6
	packh2	.l2	b20, b16, b20
	spacku4	.s2	b6, b20, b6
	spacku4	.s1	a22, a13, a4
	stdw	.d1t1	a5:a4, *-a25[1]
	stdw	.d1t2	b7:b6, *-a27[1]
.Ldone_k_gx_2:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t1	*+b15[3], a10
	ldw	.d2t1	*+b15[4], a11
	ldw	.d2t1	*+b15[5], a13
	ldw	.d2t1	*+b15[6], a15
	ldw	.d2t2	*+b15[7], b3
	ldw	.d2t2	*+b15[8], b10
	ldw	.d2t2	*+b15[9], b11
	ldw	.d2t2	*+b15[10], b12
	ldw	.d2t2	*+b15[11], b13
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	48, b15
	nop	1
.Lflat_k_gx_2:		; n < 5
	add	.l2	-2, b2, b17
.Lfl_k_gx_2:
	nop	6
	ldndw	.d2t1	*b23++[1], a7:a6
	nop	3
	ldndw	.d1t2	*a23++[1], b5:b4
	unpklu4	.s1	a6, a26
	nop	2
	unpkhu4	.s1	a6, a6
	shl	.s1	a26, 2, a4
||	unpkhu4	.l2x	a7, b3
||	unpkhu4	.l1x	b4, a26
	shl	.s1	a6, 2, a17
||	unpklu4	.s2x	a7, b6
	unpklu4	.l1x	b4, a0
	ldndw	.d1t1	*a21++[1], a9:a8
||	dotp2	.m2x	b31, a17, b13
||	unpklu4	.s2	b5, b4
	nop	1
	dotp2	.m2x	b31, a4, b26
	mpylir	.m1	a0, a19, a30
	nop	1
	add	.d2	b13, b19, b11
||	mpylir	.m1	a26, a19, a11
	unpklu4	.l2x	a8, b0
||	unpkhu4	.l1	a8, a0
||	mpyhir	.m1	a0, a19, a2
||	mpyhir	.m2	b4, b21, b24
	shl	.s2	b6, 2, b8
||	mpyhir	.m1	a26, a19, a30
||	mpylir	.m2	b4, b21, b5
	dotp2	.m1	a4, a16, a5
||	unpkhu4	.l1	a9, a8
	dotp2	.m1	a4, a1, a0
||	dotp2	.m2	b8, b31, b28
||	unpklu4	.l1	a9, a9
	dotp2	.m1	a17, a16, a28
||	packh2	.s2	b11, b11, b9
||	mpyhir	.m2	b0, b21, b12
||	pack2	.l1	a2, a30, a2
||	unpkhu4	.l2	b5, b11
	add	.d2	b26, b19, b0
||	mpylir	.m2	b0, b21, b11
||	mpyhir	.m1	a0, a19, a15
||	pack2	.l1	a30, a11, a30
||	pack2	.s2	b24, b5, b24
	dotp2	.m2	b8, b27, b30
||	shl	.s2	b3, 2, b26
||	mpylir	.m1	a0, a19, a10
	packh2	.l2	b0, b0, b7
||	dotp2	.m1	a17, a1, a24
||	mpylir	.m2	b11, b21, b10
	add	.d1	a0, a29, a7
||	add	.d2	b28, b19, b0
||	mpyhir	.m2	b11, b21, b28
	pack2	.l2	b12, b11, b11
||	mpylir	.m1	a8, a19, a18
	add	.d1	a28, a31, a28
||	dotp2	.m2	b8, b29, b10
||	add2	.d2	b11, b7, b1
||	pack2	.l1	a15, a10, a8
||	mpyhir	.m1	a8, a19, a30
	add	.d1	a5, a31, a2
||	add	.l2	b30, b25, b30
||	mpylir	.m1	a9, a19, a2
||	add2	.l1x	a2, b7, a20
	dotp2	.m2	b26, b29, b8
||	add2	.d1x	a30, b9, a3
	packh2	.l1	a7, a2, a24
||	add	.d1	a24, a29, a2
||	dotp2	.m2	b26, b27, b10
||	add2	.d2x	b9, a8, b22
||	mpyhir	.m1	a9, a19, a15
||	pack2	.l2	b28, b10, b28
	packh2	.l1	a2, a28, a18
||	packh2	.l2	b0, b0, b13
||	dotp2	.m2	b26, b31, b9
||	pack2	.s1	a30, a18, a28
	add	.d2	b10, b18, b9
	add	.d2	b8, b18, b4
	packh2	.s2	b9, b30, b16
||	add	.d2	b10, b25, b30
	packh2	.l2	b4, b30, b30
||	pack2	.s1	a15, a2, a4
||	add2	.d2	b24, b13, b20
	add	.d2	b9, b19, b13
||	add2	.d1x	a4, b13, a22
	packh2	.l2	b13, b13, b13
	add2	.d2	b28, b13, b10
	add2	.d1x	a28, b13, a11
||	packh2	.l1	a20, a24, a6
	pack2	.s1	a20, a24, a13
||	pack2	.l2	b10, b30, b13
||	packh2	.s2	b10, b30, b28
	pack2	.l1x	a11, b30, a20
||	packh2	.s1x	a11, b30, a11
	pack2	.s2x	b1, a24, b11
||	packh2	.l2x	b1, a24, b8
||	spacku4	.s1	a13, a6, a6
	spacku4	.s1	a20, a11, a5
||	spacku4	.s2	b13, b28, b7
	pack2	.s2x	b22, a18, b22
||	packh2	.l2x	b22, a18, b12
||	pack2	.l1	a3, a18, a11
||	packh2	.s1	a3, a18, a30
	spacku4	.s2	b22, b12, b9
||	spacku4	.s1	a11, a30, a7
	spacku4	.s2	b11, b8, b8
||	stdw	.d1t1	a7:a6, *a27++[2]
	stdw	.d1t2	b9:b8, *a25++[2]
	pack2	.s1x	a22, b16, a22
||	packh2	.l1x	a22, b16, a13
||	pack2	.l2	b20, b16, b6
||	bdec	.s2	.Lfl_k_gx_2, b17
	packh2	.l2	b20, b16, b20
	spacku4	.s2	b6, b20, b6
	spacku4	.s1	a22, a13, a4
	stdw	.d1t1	a5:a4, *-a25[1]
	stdw	.d1t2	b7:b6, *-a27[1]
	b	.s2	.Ldone_k_gx_2
	nop	5

; k_gx_3: 112 instructions, 16 cycles per iteration (the units allow 15), 4 iterations overlap
;   k: k1 k2 ke kt1 kt2 kte ky2 pa pb pc qa qb
	.global	k_gx_3
	.section .text.k_gx_3,"ax",@progbits
	.align	5
k_gx_3:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-48, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	4, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	stw	.d2t1	a10, *+b15[3]
	stw	.d2t1	a11, *+b15[4]
	stw	.d2t1	a12, *+b15[5]
	stw	.d2t1	a13, *+b15[6]
	stw	.d2t1	a14, *+b15[7]
	stw	.d2t1	a15, *+b15[8]
	stw	.d2t2	b3, *+b15[9]
	stw	.d2t2	b10, *+b15[10]
	stw	.d2t2	b11, *+b15[11]
	stw	.d2t2	b13, *+b15[12]
	ldw	.d2t2	*+b1[0], b21
	ldw	.d2t2	*+b1[1], b27
	ldw	.d2t2	*+b1[2], b19
	ldw	.d1t1	*+a0[0], a8
||	ldw	.d2t2	*+b1[3], b31
	ldw	.d1t1	*+a0[1], a23
||	ldw	.d2t2	*+b1[4], b18
	ldw	.d1t1	*+a0[2], a19
||	ldw	.d2t2	*+b1[5], b25
	ldw	.d1t1	*+a0[3], a1
||	ldw	.d2t2	*+b1[6], b29
	ldw	.d1t1	*+a0[4], a9
||	ldw	.d2t2	*+b1[8], b3
	ldw	.d1t1	*+a0[5], a29
||	ldw	.d2t2	*+b1[9], b23
	ldw	.d1t1	*+a0[6], a25
||	ldw	.d2t2	*+b1[10], b20
	ldw	.d1t1	*+a0[7], a3
||	ldw	.d2t2	*+b1[11], b17
||	[b0]	b	.s2	.Lflat_k_gx_3
	nop	4
	add	.l1x	-5, b2, a17
	nop	7
	ldndw	.d2t2	*b23++[1], b7:b6
||	nop
||	nop
||	nop
||	nop
||	nop
	nop	1
	ldndw	.d2t2	*b3++[1], b5:b4
	ldndw	.d1t1	*a3++[1], a7:a6
	nop	3
	unpkhu4	.l2	b7, b4
||	unpklu4	.l1x	b4, a30
||	unpkhu4	.s2	b4, b13
	shl	.s2	b4, 2, b22
||	unpkhu4	.l1	a7, a11
||	mpylir	.m1	a30, a25, a0
	unpkhu4	.l2	b6, b9
||	unpklu4	.l1	a7, a2
||	mpyhir	.m1	a11, a25, a14
||	unpkhu4	.s2	b5, b11
	unpklu4	.s1x	b6, a22
||	unpklu4	.l2	b7, b28
||	mpylir	.m2	b11, b29, b30
	unpkhu4	.l2x	a6, b7
||	mpyhir	.m2	b13, b29, b7
	unpklu4	.s1	a6, a28
||	mpylir	.m1	a11, a25, a13
||	mpylir	.m2	b13, b29, b8
	shl	.s1x	b9, 2, a30
||	mpylir	.m2	b7, b29, b26
||	mpyhir	.m1	a30, a25, a20
	mpyhir	.m2	b7, b29, b7
	mpylir	.m1	a2, a25, a0
||	mpyhir	.m2	b11, b29, b5
	ldndw	.d2t2	*b23++[1], b7:b6
||	dotp2	.m2	b22, b27, b5
||	mpyhir	.m1	a2, a25, a13
||	pack2	.s1	a14, a13, a24
||	pack2	.l2	b7, b8, b9
	dotp2	.m1	a30, a19, a5
||	shl	.s2	b28, 2, b8
||	dotp2	.m2	b22, b19, b28
||	pack2	.s1	a20, a0, a31
	ldndw	.d2t2	*b3++[1], b5:b4
||	dotp2	.m1	a30, a8, a13
||	dotp2	.m2	b8, b27, b5
||	pack2	.s2	b7, b26, b26
||	unpklu4	.l2	b5, b7
	ldndw	.d1t1	*a3++[1], a7:a6
||	mpylir	.m1	a28, a25, a22
||	mpyhir	.m2	b7, b29, b10
||	pack2	.l2	b5, b30, b11
	mpyhir	.m1	a28, a25, a11
||	pack2	.s1	a13, a0, a28
||	mpylir	.m2	b7, b29, b22
	shl	.s1	a22, 2, a0
||	dotp2	.m2	b8, b21, b4
||	dotp2	.m1x	a19, b8, a22
||	add	.d2	b5, b18, b30
||	add	.l2	b28, b25, b4
	add	.d1	a13, a1, a4
||	dotp2	.m1	a30, a23, a12
||	add	.l1	a5, a29, a7
||	add	.s2	b5, b18, b28
||	packh2	.l2	b4, b4, b0
	dotp2	.m1	a0, a8, a15
||	packh2	.s1	a7, a7, a13
||	unpkhu4	.l2	b7, b4
||	dotp2	.m2	b22, b21, b7
||	unpklu4	.l1x	b4, a30
||	unpkhu4	.s2	b4, b13
||	add2	.d2	b11, b0, b24
	shl	.s2	b4, 2, b22
||	pack2	.s1	a11, a22, a26
||	unpkhu4	.l1	a7, a11
||	mpylir	.m1	a30, a25, a0
||	pack2	.l2	b10, b22, b10
	unpkhu4	.l2	b6, b9
||	add	.d2	b4, b31, b4
||	add	.s1	a22, a29, a22
||	unpklu4	.l1	a7, a2
||	mpyhir	.m1	a11, a25, a14
||	add2	.d1x	a13, b9, a7
||	unpkhu4	.s2	b5, b11
	unpklu4	.s1x	b6, a22
||	dotp2	.m1	a0, a23, a24
||	unpklu4	.l2	b7, b28
||	packh2	.s2	b28, b4, b4
||	packh2	.l1	a22, a22, a14
||	mpylir	.m2	b11, b29, b30
	dotp2	.m1	a0, a19, a20
||	add	.d2	b7, b31, b6
||	unpkhu4	.l2x	a6, b7
||	add2	.d1x	a13, b26, a27
||	mpyhir	.m2	b13, b29, b7
	packh2	.l2	b30, b6, b1
||	unpklu4	.s1	a6, a28
||	add2	.d1	a28, a14, a6
||	mpylir	.m1	a11, a25, a13
||	mpylir	.m2	b13, b29, b8
||	add2	.d2x	b10, a14, b6
	shl	.s1x	b9, 2, a30
||	add	.d1	a12, a9, a11
||	mpylir	.m2	b7, b29, b26
||	add2	.d2x	b0, a24, b16
||	mpyhir	.m1	a30, a25, a20
||	pack2	.l2	b4, b6, b26
	add	.d1	a15, a1, a11
||	packh2	.l1	a11, a4, a18
||	mpyhir	.m2	b7, b29, b7
||	packh2	.l2	b4, b6, b8
||	pack2	.s2	b1, b24, b9
	add	.d1	a20, a29, a20
||	mpylir	.m1	a2, a25, a0
||	spacku4	.s2	b26, b8, b6
||	mpyhir	.m2	b11, b29, b5
||	packh2	.l2	b1, b24, b26
	ldndw	.d2t2	*b23++[1], b7:b6
||	add	.d1	a24, a9, a2
||	packh2	.l1	a20, a20, a13
||	dotp2	.m2	b22, b27, b5
||	mpyhir	.m1	a2, a25, a13
||	pack2	.s1	a14, a13, a24
||	pack2	.l2	b7, b8, b9
||	spacku4	.s2	b9, b26, b7
	dotp2	.m1	a30, a19, a5
||	shl	.s2	b28, 2, b8
||	dotp2	.m2	b22, b19, b28
||	pack2	.s1	a20, a0, a31
||	add2	.d1	a31, a13, a20
||	stdw	.d2t2	b7:b6, *+b17[1]
	ldndw	.d2t2	*b3++[1], b5:b4
||	packh2	.l1	a2, a11, a21
||	dotp2	.m1	a30, a8, a13
||	dotp2	.m2	b8, b27, b5
||	add2	.d1	a26, a13, a16
||	pack2	.s2	b7, b26, b26
||	unpklu4	.l2	b5, b7
	ldndw	.d1t1	*a3++[1], a7:a6
||	mpylir	.m1	a28, a25, a22
||	mpyhir	.m2	b7, b29, b10
||	pack2	.l2	b5, b30, b11
	mpyhir	.m1	a28, a25, a11
||	pack2	.s1	a13, a0, a28
||	pack2	.l2x	b4, a6, b30
||	packh2	.s2x	b4, a6, b4
||	pack2	.l1	a18, a7, a4
||	mpylir	.m2	b7, b29, b22
	shl	.s1	a22, 2, a0
||	dotp2	.m2	b8, b21, b4
||	dotp2	.m1x	a19, b8, a22
||	add	.d2	b5, b18, b30
||	add	.l2	b28, b25, b4
||	spacku4	.s2	b30, b4, b8
||	packh2	.l1	a18, a7, a7
	add	.d1	a13, a1, a4
||	dotp2	.m1	a30, a23, a12
||	add	.l1	a5, a29, a7
||	add	.s2	b5, b18, b28
||	packh2	.l2	b4, b4, b0
||	spacku4	.s1	a4, a7, a5
	dotp2	.m1	a0, a8, a15
||	packh2	.s1	a7, a7, a13
||	unpkhu4	.l2	b7, b4
||	dotp2	.m2	b22, b21, b7
||	unpklu4	.l1x	b4, a30
||	unpkhu4	.s2	b4, b13
||	add2	.d2	b11, b0, b24
	shl	.s2	b4, 2, b22
||	pack2	.s1	a11, a22, a26
||	unpkhu4	.l1	a7, a11
||	mpylir	.m1	a30, a25, a0
||	pack2	.l2	b10, b22, b10
.Lloop_k_gx_3:
	unpkhu4	.l2	b6, b9
||	add	.d2	b4, b31, b4
||	add	.s1	a22, a29, a22
||	unpklu4	.l1	a7, a2
||	mpyhir	.m1	a11, a25, a14
||	add2	.d1x	a13, b9, a7
||	unpkhu4	.s2	b5, b11
	unpklu4	.s1x	b6, a22
||	dotp2	.m1	a0, a23, a24
||	unpklu4	.l2	b7, b28
||	packh2	.s2	b28, b4, b4
||	packh2	.l1	a22, a22, a14
||	mpylir	.m2	b11, b29, b30
	dotp2	.m1	a0, a19, a20
||	add	.d2	b7, b31, b6
||	unpkhu4	.l2x	a6, b7
||	add2	.d1x	a13, b26, a27
||	pack2	.l1	a18, a27, a13
||	packh2	.s1	a18, a27, a10
||	pack2	.s2	b1, b16, b26
||	mpyhir	.m2	b13, b29, b7
	packh2	.l2	b30, b6, b1
||	unpklu4	.s1	a6, a28
||	add2	.d1	a28, a14, a6
||	mpylir	.m1	a11, a25, a13
||	packh2	.s2	b1, b16, b16
||	packh2	.l1	a21, a20, a18
||	mpylir	.m2	b13, b29, b8
||	add2	.d2x	b10, a14, b6
	shl	.s1x	b9, 2, a30
||	add	.d1	a12, a9, a11
||	mpylir	.m2	b7, b29, b26
||	add2	.d2x	b0, a24, b16
||	spacku4	.s2	b26, b16, b9
||	mpyhir	.m1	a30, a25, a20
||	pack2	.l1	a21, a20, a20
||	pack2	.l2	b4, b6, b26
	add	.d1	a15, a1, a11
||	packh2	.l1	a11, a4, a18
||	mpyhir	.m2	b7, b29, b7
||	stdw	.d2t2	b9:b8, *+b20[1]
||	spacku4	.s1	a20, a18, a4
||	packh2	.l2	b4, b6, b8
||	pack2	.s2	b1, b24, b9
	add	.d1	a20, a29, a20
||	pack2	.l1	a21, a16, a4
||	spacku4	.s1	a13, a10, a5
||	mpylir	.m1	a2, a25, a0
||	spacku4	.s2	b26, b8, b6
||	mpyhir	.m2	b11, b29, b5
||	packh2	.l2	b1, b24, b26
||	stdw	.d2t1	a5:a4, *b17++[2]
	ldndw	.d2t2	*b23++[1], b7:b6
||	add	.d1	a24, a9, a2
||	packh2	.l1	a20, a20, a13
||	dotp2	.m2	b22, b27, b5
||	mpyhir	.m1	a2, a25, a13
||	pack2	.s1	a14, a13, a24
||	pack2	.l2	b7, b8, b9
||	spacku4	.s2	b9, b26, b7
	dotp2	.m1	a30, a19, a5
||	shl	.s2	b28, 2, b8
||	dotp2	.m2	b22, b19, b28
||	packh2	.l1	a21, a16, a21
||	pack2	.s1	a20, a0, a31
||	add2	.d1	a31, a13, a20
||	stdw	.d2t2	b7:b6, *+b17[1]
	ldndw	.d2t2	*b3++[1], b5:b4
||	packh2	.l1	a2, a11, a21
||	dotp2	.m1	a30, a8, a13
||	dotp2	.m2	b8, b27, b5
||	add2	.d1	a26, a13, a16
||	spacku4	.s1	a4, a21, a4
||	pack2	.s2	b7, b26, b26
||	unpklu4	.l2	b5, b7
	ldndw	.d1t1	*a3++[1], a7:a6
||	mpylir	.m1	a28, a25, a22
||	mpyhir	.m2	b7, b29, b10
||	pack2	.l2	b5, b30, b11
||	bdec	.s1	.Lloop_k_gx_3, a17
	mpyhir	.m1	a28, a25, a11
||	pack2	.s1	a13, a0, a28
||	pack2	.l2x	b4, a6, b30
||	packh2	.s2x	b4, a6, b4
||	stdw	.d2t1	a5:a4, *b20++[2]
||	pack2	.l1	a18, a7, a4
||	mpylir	.m2	b7, b29, b22
	shl	.s1	a22, 2, a0
||	dotp2	.m2	b8, b21, b4
||	dotp2	.m1x	a19, b8, a22
||	add	.d2	b5, b18, b30
||	add	.l2	b28, b25, b4
||	spacku4	.s2	b30, b4, b8
||	packh2	.l1	a18, a7, a7
	add	.d1	a13, a1, a4
||	dotp2	.m1	a30, a23, a12
||	add	.l1	a5, a29, a7
||	add	.s2	b5, b18, b28
||	packh2	.l2	b4, b4, b0
||	spacku4	.s1	a4, a7, a5
	dotp2	.m1	a0, a8, a15
||	packh2	.s1	a7, a7, a13
||	unpkhu4	.l2	b7, b4
||	dotp2	.m2	b22, b21, b7
||	unpklu4	.l1x	b4, a30
||	unpkhu4	.s2	b4, b13
||	add2	.d2	b11, b0, b24
	shl	.s2	b4, 2, b22
||	pack2	.s1	a11, a22, a26
||	unpkhu4	.l1	a7, a11
||	mpylir	.m1	a30, a25, a0
||	pack2	.l2	b10, b22, b10
; epilog
	unpkhu4	.l2	b6, b9
||	add	.d2	b4, b31, b4
||	add	.s1	a22, a29, a22
||	unpklu4	.l1	a7, a2
||	mpyhir	.m1	a11, a25, a14
||	add2	.d1x	a13, b9, a7
||	unpkhu4	.s2	b5, b11
	unpklu4	.s1x	b6, a22
||	dotp2	.m1	a0, a23, a24
||	unpklu4	.l2	b7, b28
||	packh2	.s2	b28, b4, b4
||	packh2	.l1	a22, a22, a14
||	mpylir	.m2	b11, b29, b30
	dotp2	.m1	a0, a19, a20
||	add	.d2	b7, b31, b6
||	unpkhu4	.l2x	a6, b7
||	add2	.d1x	a13, b26, a27
||	pack2	.l1	a18, a27, a13
||	packh2	.s1	a18, a27, a10
||	pack2	.s2	b1, b16, b26
||	mpyhir	.m2	b13, b29, b7
	packh2	.l2	b30, b6, b1
||	unpklu4	.s1	a6, a28
||	add2	.d1	a28, a14, a6
||	mpylir	.m1	a11, a25, a13
||	packh2	.s2	b1, b16, b16
||	packh2	.l1	a21, a20, a18
||	mpylir	.m2	b13, b29, b8
||	add2	.d2x	b10, a14, b6
	shl	.s1x	b9, 2, a30
||	add	.d1	a12, a9, a11
||	mpylir	.m2	b7, b29, b26
||	add2	.d2x	b0, a24, b16
||	spacku4	.s2	b26, b16, b9
||	mpyhir	.m1	a30, a25, a20
||	pack2	.l1	a21, a20, a20
||	pack2	.l2	b4, b6, b26
	add	.d1	a15, a1, a11
||	packh2	.l1	a11, a4, a18
||	mpyhir	.m2	b7, b29, b7
||	stdw	.d2t2	b9:b8, *+b20[1]
||	spacku4	.s1	a20, a18, a4
||	packh2	.l2	b4, b6, b8
||	pack2	.s2	b1, b24, b9
	add	.d1	a20, a29, a20
||	pack2	.l1	a21, a16, a4
||	spacku4	.s1	a13, a10, a5
||	mpylir	.m1	a2, a25, a0
||	spacku4	.s2	b26, b8, b6
||	mpyhir	.m2	b11, b29, b5
||	packh2	.l2	b1, b24, b26
||	stdw	.d2t1	a5:a4, *b17++[2]
	add	.d1	a24, a9, a2
||	packh2	.l1	a20, a20, a13
||	dotp2	.m2	b22, b27, b5
||	mpyhir	.m1	a2, a25, a13
||	pack2	.s1	a14, a13, a24
||	pack2	.l2	b7, b8, b9
||	spacku4	.s2	b9, b26, b7
	dotp2	.m1	a30, a19, a5
||	shl	.s2	b28, 2, b8
||	dotp2	.m2	b22, b19, b28
||	packh2	.l1	a21, a16, a21
||	pack2	.s1	a20, a0, a31
||	add2	.d1	a31, a13, a20
||	stdw	.d2t2	b7:b6, *+b17[1]
	packh2	.l1	a2, a11, a21
||	dotp2	.m1	a30, a8, a13
||	dotp2	.m2	b8, b27, b5
||	add2	.d1	a26, a13, a16
||	spacku4	.s1	a4, a21, a4
||	pack2	.s2	b7, b26, b26
||	unpklu4	.l2	b5, b7
	mpylir	.m1	a28, a25, a22
||	mpyhir	.m2	b7, b29, b10
||	pack2	.l2	b5, b30, b11
	mpyhir	.m1	a28, a25, a11
||	pack2	.s1	a13, a0, a28
||	pack2	.l2x	b4, a6, b30
||	packh2	.s2x	b4, a6, b4
||	stdw	.d2t1	a5:a4, *b20++[2]
||	pack2	.l1	a18, a7, a4
||	mpylir	.m2	b7, b29, b22
	shl	.s1	a22, 2, a0
||	dotp2	.m2	b8, b21, b4
||	dotp2	.m1x	a19, b8, a22
||	add	.d2	b5, b18, b30
||	add	.l2	b28, b25, b4
||	spacku4	.s2	b30, b4, b8
||	packh2	.l1	a18, a7, a7
	add	.d1	a13, a1, a4
||	dotp2	.m1	a30, a23, a12
||	add	.l1	a5, a29, a7
||	add	.s2	b5, b18, b28
||	packh2	.l2	b4, b4, b0
||	spacku4	.s1	a4, a7, a5
	dotp2	.m1	a0, a8, a15
||	packh2	.s1	a7, a7, a13
||	dotp2	.m2	b22, b21, b7
||	add2	.d2	b11, b0, b24
	pack2	.s1	a11, a22, a26
||	pack2	.l2	b10, b22, b10
	add	.d2	b4, b31, b4
||	add	.s1	a22, a29, a22
||	add2	.d1x	a13, b9, a7
	dotp2	.m1	a0, a23, a24
||	packh2	.s2	b28, b4, b4
||	packh2	.l1	a22, a22, a14
	dotp2	.m1	a0, a19, a20
||	add	.d2	b7, b31, b6
||	add2	.d1x	a13, b26, a27
||	pack2	.l1	a18, a27, a13
||	packh2	.s1	a18, a27, a10
||	pack2	.s2	b1, b16, b26
	packh2	.l2	b30, b6, b1
||	add2	.d1	a28, a14, a6
||	packh2	.s2	b1, b16, b16
||	packh2	.l1	a21, a20, a18
||	add2	.d2x	b10, a14, b6
	add	.d1	a12, a9, a11
||	add2	.d2x	b0, a24, b16
||	spacku4	.s2	b26, b16, b9
||	pack2	.l1	a21, a20, a20
||	pack2	.l2	b4, b6, b26
	add	.d1	a15, a1, a11
||	packh2	.l1	a11, a4, a18
||	stdw	.d2t2	b9:b8, *+b20[1]
||	spacku4	.s1	a20, a18, a4
||	packh2	.l2	b4, b6, b8
||	pack2	.s2	b1, b24, b9
	add	.d1	a20, a29, a20
||	pack2	.l1	a21, a16, a4
||	spacku4	.s1	a13, a10, a5
||	spacku4	.s2	b26, b8, b6
||	packh2	.l2	b1, b24, b26
||	stdw	.d2t1	a5:a4, *b17++[2]
	add	.d1	a24, a9, a2
||	packh2	.l1	a20, a20, a13
||	spacku4	.s2	b9, b26, b7
	packh2	.l1	a21, a16, a21
||	add2	.d1	a31, a13, a20
||	stdw	.d2t2	b7:b6, *+b17[1]
	packh2	.l1	a2, a11, a21
||	add2	.d1	a26, a13, a16
||	spacku4	.s1	a4, a21, a4
	nop	1
	pack2	.l2x	b4, a6, b30
||	packh2	.s2x	b4, a6, b4
||	stdw	.d2t1	a5:a4, *b20++[2]
||	pack2	.l1	a18, a7, a4
	spacku4	.s2	b30, b4, b8
||	packh2	.l1	a18, a7, a7
	spacku4	.s1	a4, a7, a5
	nop	4
	pack2	.l1	a18, a27, a13
||	packh2	.s1	a18, a27, a10
||	pack2	.s2	b1, b16, b26
	packh2	.s2	b1, b16, b16
||	packh2	.l1	a21, a20, a18
	spacku4	.s2	b26, b16, b9
||	pack2	.l1	a21, a20, a20
	stdw	.d2t2	b9:b8, *+b20[1]
||	spacku4	.s1	a20, a18, a4
	pack2	.l1	a21, a16, a4
||	spacku4	.s1	a13, a10, a5
||	stdw	.d2t1	a5:a4, *b17++[2]
	nop	1
	packh2	.l1	a21, a16, a21
	spacku4	.s1	a4, a21, a4
	nop	1
	stdw	.d2t1	a5:a4, *b20++[2]
.Ldone_k_gx_3:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t1	*+b15[3], a10
	ldw	.d2t1	*+b15[4], a11
	ldw	.d2t1	*+b15[5], a12
	ldw	.d2t1	*+b15[6], a13
	ldw	.d2t1	*+b15[7], a14
	ldw	.d2t1	*+b15[8], a15
	ldw	.d2t2	*+b15[9], b3
	ldw	.d2t2	*+b15[10], b10
	ldw	.d2t2	*+b15[11], b11
	ldw	.d2t2	*+b15[12], b13
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	48, b15
	nop	1
.Lflat_k_gx_3:		; n < 4
	add	.l1x	-2, b2, a17
.Lfl_k_gx_3:
	nop	7
	ldndw	.d2t2	*b23++[1], b7:b6
	nop	1
	ldndw	.d2t2	*b3++[1], b5:b4
	ldndw	.d1t1	*a3++[1], a7:a6
	nop	3
	unpkhu4	.l2	b7, b4
||	unpklu4	.l1x	b4, a30
||	unpkhu4	.s2	b4, b13
	shl	.s2	b4, 2, b22
||	unpkhu4	.l1	a7, a11
||	mpylir	.m1	a30, a25, a0
	unpkhu4	.l2	b6, b9
||	unpklu4	.l1	a7, a2
||	mpyhir	.m1	a11, a25, a14
||	unpkhu4	.s2	b5, b11
	unpklu4	.s1x	b6, a22
||	unpklu4	.l2	b7, b28
||	mpylir	.m2	b11, b29, b30
	unpkhu4	.l2x	a6, b7
||	mpyhir	.m2	b13, b29, b7
	unpklu4	.s1	a6, a28
||	mpylir	.m1	a11, a25, a13
||	mpylir	.m2	b13, b29, b8
	shl	.s1x	b9, 2, a30
||	mpylir	.m2	b7, b29, b26
||	mpyhir	.m1	a30, a25, a20
	mpyhir	.m2	b7, b29, b7
	mpylir	.m1	a2, a25, a0
||	mpyhir	.m2	b11, b29, b5
	dotp2	.m2	b22, b27, b5
||	mpyhir	.m1	a2, a25, a13
||	pack2	.s1	a14, a13, a24
||	pack2	.l2	b7, b8, b9
	dotp2	.m1	a30, a19, a5
||	shl	.s2	b28, 2, b8
||	dotp2	.m2	b22, b19, b28
||	pack2	.s1	a20, a0, a31
	dotp2	.m1	a30, a8, a13
||	dotp2	.m2	b8, b27, b5
||	pack2	.s2	b7, b26, b26
||	unpklu4	.l2	b5, b7
	mpylir	.m1	a28, a25, a22
||	mpyhir	.m2	b7, b29, b10
||	pack2	.l2	b5, b30, b11
	mpyhir	.m1	a28, a25, a11
||	pack2	.s1	a13, a0, a28
||	mpylir	.m2	b7, b29, b22
	shl	.s1	a22, 2, a0
||	dotp2	.m2	b8, b21, b4
||	dotp2	.m1x	a19, b8, a22
||	add	.d2	b5, b18, b30
||	add	.l2	b28, b25, b4
	add	.d1	a13, a1, a4
||	dotp2	.m1	a30, a23, a12
||	add	.l1	a5, a29, a7
||	add	.s2	b5, b18, b28
||	packh2	.l2	b4, b4, b0
	dotp2	.m1	a0, a8, a15
||	packh2	.s1	a7, a7, a13
||	dotp2	.m2	b22, b21, b7
||	add2	.d2	b11, b0, b24
	pack2	.s1	a11, a22, a26
||	pack2	.l2	b10, b22, b10
	add	.d2	b4, b31, b4
||	add	.s1	a22, a29, a22
||	add2	.d1x	a13, b9, a7
	dotp2	.m1	a0, a23, a24
||	packh2	.s2	b28, b4, b4
||	packh2	.l1	a22, a22, a14
	dotp2	.m1	a0, a19, a20
||	add	.d2	b7, b31, b6
||	add2	.d1x	a13, b26, a27
	packh2	.l2	b30, b6, b1
||	add2	.d1	a28, a14, a6
||	add2	.d2x	b10, a14, b6
	add	.d1	a12, a9, a11
||	add2	.d2x	b0, a24, b16
||	pack2	.l2	b4, b6, b26
	add	.d1	a15, a1, a11
||	packh2	.l1	a11, a4, a18
||	packh2	.l2	b4, b6, b8
||	pack2	.s2	b1, b24, b9
	add	.d1	a20, a29, a20
||	spacku4	.s2	b26, b8, b6
||	packh2	.l2	b1, b24, b26
	add	.d1	a24, a9, a2
||	packh2	.l1	a20, a20, a13
||	spacku4	.s2	b9, b26, b7
	add2	.d1	a31, a13, a20
||	stdw	.d2t2	b7:b6, *+b17[1]
	packh2	.l1	a2, a11, a21
||	add2	.d1	a26, a13, a16
	nop	1
	pack2	.l2x	b4, a6, b30
||	packh2	.s2x	b4, a6, b4
||	pack2	.l1	a18, a7, a4
	spacku4	.s2	b30, b4, b8
||	packh2	.l1	a18, a7, a7
	spacku4	.s1	a4, a7, a5
	nop	4
	pack2	.l1	a18, a27, a13
||	packh2	.s1	a18, a27, a10
||	pack2	.s2	b1, b16, b26
	packh2	.s2	b1, b16, b16
||	packh2	.l1	a21, a20, a18
	spacku4	.s2	b26, b16, b9
||	pack2	.l1	a21, a20, a20
	stdw	.d2t2	b9:b8, *+b20[1]
||	spacku4	.s1	a20, a18, a4
	pack2	.l1	a21, a16, a4
||	spacku4	.s1	a13, a10, a5
||	stdw	.d2t1	a5:a4, *b17++[2]
	bdec	.s1	.Lfl_k_gx_3, a17
	packh2	.l1	a21, a16, a21
	spacku4	.s1	a4, a21, a4
	nop	1
	stdw	.d2t1	a5:a4, *b20++[2]
	nop	1
	b	.s2	.Ldone_k_gx_3
	nop	5

; k_hup: 48 instructions, 10 cycles per iteration (the units allow 9), 5 iterations overlap
;   k: s r32 t d
	.global	k_hup
	.section .text.k_hup,"ax",@progbits
	.align	5
k_hup:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-8, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	5, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	ldw	.d1t1	*+a0[0], a19
||	ldw	.d2t2	*+b1[1], b19
	ldw	.d1t1	*+a0[2], a21
||	ldw	.d2t2	*+b1[3], b21
||	[b0]	b	.s2	.Lflat_k_hup
	nop	4
	add	.l2	-6, b2, b17
	nop	9
	lddw	.d1t1	*+a21[3], a5:a4
||	nop
||	nop
||	nop
||	nop
	lddw	.d1t1	*+a21[1], a7:a6
	nop	3
	shru	.s1	a5, 20, a17
	shru	.s1	a7, 20, a23
||	ldndw	.d1t2	*+a19(a17), b9:b8
	extu	.s1	a7, 22, 22, a25
||	ldndw	.d1t2	*+a19(a23), b5:b4
	ldndw	.d1t2	*+a19(a25), b5:b4
	lddw	.d1t1	*a21++[4], a9:a8
||	extu	.s1	a7, 12, 22, a7
	lddw	.d1t1	*+a21[3], a5:a4
	lddw	.d1t1	*+a21[1], a7:a6
||	extu	.s1	a5, 12, 22, a9
||	packl4	.l2	b9, b8, b7
	lddw	.d1t2	*-a21[2], b5:b4
||	packl4	.l2	b5, b4, b9
||	shl	.s1	a6, 8, a17
	packh4	.l2	b5, b4, b5
||	ldndw	.d1t1	*+a19(a9), a17:a16
||	shl	.s1	a4, 8, a25
||	dotpu4	.m2x	b7, a4, b23
	ldndw	.d1t1	*+a19(a7), a17:a16
||	dotpu4	.m1x	a17, b9, a23
||	extu	.s1	a5, 22, 22, a7
	dotpu4	.m1x	a6, b9, a25
||	shru	.s1	a5, 20, a17
||	ldndw	.d1t2	*+a19(a7), b9:b8
||	dotpu4	.m2x	b7, a25, b25
	shru	.s1	a7, 20, a23
||	dotpsu4	.m1x	a8, b5, a17
||	ldndw	.d1t2	*+a19(a17), b9:b8
	extu	.s1	a7, 22, 22, a25
||	ldndw	.d1t2	*+a19(a23), b5:b4
	ldndw	.d1t2	*+a19(a25), b5:b4
||	packh4	.l1	a17, a16, a8
	lddw	.d1t1	*a21++[4], a9:a8
||	extu	.s1	a7, 12, 22, a7
||	packh4	.l1	a17, a16, a27
	lddw	.d1t1	*+a21[3], a5:a4
||	dotpsu4	.m1	a9, a27, a4
||	pack2	.l1	a17, a25, a17
||	packh4	.l2	b9, b8, b5
||	dotpsu4	.m2x	b5, a8, b4
	lddw	.d1t1	*+a21[1], a7:a6
||	extu	.s1	a5, 12, 22, a9
||	packl4	.l2	b9, b8, b7
||	dotpsu4	.m2	b4, b5, b25
	lddw	.d1t2	*-a21[2], b5:b4
||	packl4	.l2	b5, b4, b9
||	shl	.s1	a6, 8, a17
||	add2	.s2x	b19, a17, b27
	packh4	.l2	b5, b4, b5
||	ldndw	.d1t1	*+a19(a9), a17:a16
||	shl	.s1	a4, 8, a25
||	dotpu4	.m2x	b7, a4, b23
	ldndw	.d1t1	*+a19(a7), a17:a16
||	dotpu4	.m1x	a17, b9, a23
||	pack2	.l1	a4, a23, a23
||	shr2	.s2	b27, 6, b27
||	extu	.s1	a5, 22, 22, a7
||	pack2	.l2	b4, b25, b4
	dotpu4	.m1x	a6, b9, a25
||	shru	.s1	a5, 20, a17
||	ldndw	.d1t2	*+a19(a7), b9:b8
||	dotpu4	.m2x	b7, a25, b25
||	add2	.d2	b4, b19, b7
||	pack2	.l2	b25, b23, b25
	shru	.s1	a7, 20, a23
||	dotpsu4	.m1x	a8, b5, a17
||	add2	.l2x	b19, a23, b9
||	ldndw	.d1t2	*+a19(a17), b9:b8
||	shr2	.s2	b7, 6, b7
	extu	.s1	a7, 22, 22, a25
||	ldndw	.d1t2	*+a19(a23), b5:b4
||	shr2	.s2	b9, 6, b29
||	add2	.l2	b25, b19, b25
	ldndw	.d1t2	*+a19(a25), b5:b4
||	packh4	.l1	a17, a16, a8
||	shr2	.s2	b25, 6, b9
	lddw	.d1t1	*a21++[4], a9:a8
||	extu	.s1	a7, 12, 22, a7
||	packh4	.l1	a17, a16, a27
||	spacku4	.s2	b7, b9, b7
	lddw	.d1t1	*+a21[3], a5:a4
||	dotpsu4	.m1	a9, a27, a4
||	pack2	.l1	a17, a25, a17
||	packh4	.l2	b9, b8, b5
||	dotpsu4	.m2x	b5, a8, b4
||	spacku4	.s2	b29, b27, b6
.Lloop_k_hup:
	lddw	.d1t1	*+a21[1], a7:a6
||	extu	.s1	a5, 12, 22, a9
||	packl4	.l2	b9, b8, b7
||	dotpsu4	.m2	b4, b5, b25
||	stdw	.d2t2	b7:b6, *b21++[1]
	lddw	.d1t2	*-a21[2], b5:b4
||	packl4	.l2	b5, b4, b9
||	shl	.s1	a6, 8, a17
||	add2	.s2x	b19, a17, b27
	packh4	.l2	b5, b4, b5
||	ldndw	.d1t1	*+a19(a9), a17:a16
||	shl	.s1	a4, 8, a25
||	dotpu4	.m2x	b7, a4, b23
	ldndw	.d1t1	*+a19(a7), a17:a16
||	dotpu4	.m1x	a17, b9, a23
||	pack2	.l1	a4, a23, a23
||	shr2	.s2	b27, 6, b27
||	extu	.s1	a5, 22, 22, a7
||	pack2	.l2	b4, b25, b4
	dotpu4	.m1x	a6, b9, a25
||	shru	.s1	a5, 20, a17
||	ldndw	.d1t2	*+a19(a7), b9:b8
||	dotpu4	.m2x	b7, a25, b25
||	add2	.d2	b4, b19, b7
||	pack2	.l2	b25, b23, b25
||	bdec	.s2	.Lloop_k_hup, b17
	shru	.s1	a7, 20, a23
||	dotpsu4	.m1x	a8, b5, a17
||	add2	.l2x	b19, a23, b9
||	ldndw	.d1t2	*+a19(a17), b9:b8
||	shr2	.s2	b7, 6, b7
	extu	.s1	a7, 22, 22, a25
||	ldndw	.d1t2	*+a19(a23), b5:b4
||	shr2	.s2	b9, 6, b29
||	add2	.l2	b25, b19, b25
	ldndw	.d1t2	*+a19(a25), b5:b4
||	packh4	.l1	a17, a16, a8
||	shr2	.s2	b25, 6, b9
	lddw	.d1t1	*a21++[4], a9:a8
||	extu	.s1	a7, 12, 22, a7
||	packh4	.l1	a17, a16, a27
||	spacku4	.s2	b7, b9, b7
	lddw	.d1t1	*+a21[3], a5:a4
||	dotpsu4	.m1	a9, a27, a4
||	pack2	.l1	a17, a25, a17
||	packh4	.l2	b9, b8, b5
||	dotpsu4	.m2x	b5, a8, b4
||	spacku4	.s2	b29, b27, b6
; epilog
	lddw	.d1t1	*+a21[1], a7:a6
||	extu	.s1	a5, 12, 22, a9
||	packl4	.l2	b9, b8, b7
||	dotpsu4	.m2	b4, b5, b25
||	stdw	.d2t2	b7:b6, *b21++[1]
	lddw	.d1t2	*-a21[2], b5:b4
||	packl4	.l2	b5, b4, b9
||	shl	.s1	a6, 8, a17
||	add2	.s2x	b19, a17, b27
	packh4	.l2	b5, b4, b5
||	ldndw	.d1t1	*+a19(a9), a17:a16
||	shl	.s1	a4, 8, a25
||	dotpu4	.m2x	b7, a4, b23
	ldndw	.d1t1	*+a19(a7), a17:a16
||	dotpu4	.m1x	a17, b9, a23
||	pack2	.l1	a4, a23, a23
||	shr2	.s2	b27, 6, b27
||	extu	.s1	a5, 22, 22, a7
||	pack2	.l2	b4, b25, b4
	dotpu4	.m1x	a6, b9, a25
||	shru	.s1	a5, 20, a17
||	ldndw	.d1t2	*+a19(a7), b9:b8
||	dotpu4	.m2x	b7, a25, b25
||	add2	.d2	b4, b19, b7
||	pack2	.l2	b25, b23, b25
	shru	.s1	a7, 20, a23
||	dotpsu4	.m1x	a8, b5, a17
||	add2	.l2x	b19, a23, b9
||	ldndw	.d1t2	*+a19(a17), b9:b8
||	shr2	.s2	b7, 6, b7
	extu	.s1	a7, 22, 22, a25
||	ldndw	.d1t2	*+a19(a23), b5:b4
||	shr2	.s2	b9, 6, b29
||	add2	.l2	b25, b19, b25
	ldndw	.d1t2	*+a19(a25), b5:b4
||	packh4	.l1	a17, a16, a8
||	shr2	.s2	b25, 6, b9
	lddw	.d1t1	*a21++[4], a9:a8
||	extu	.s1	a7, 12, 22, a7
||	packh4	.l1	a17, a16, a27
||	spacku4	.s2	b7, b9, b7
	dotpsu4	.m1	a9, a27, a4
||	pack2	.l1	a17, a25, a17
||	packh4	.l2	b9, b8, b5
||	dotpsu4	.m2x	b5, a8, b4
||	spacku4	.s2	b29, b27, b6
	extu	.s1	a5, 12, 22, a9
||	packl4	.l2	b9, b8, b7
||	dotpsu4	.m2	b4, b5, b25
||	stdw	.d2t2	b7:b6, *b21++[1]
	lddw	.d1t2	*-a21[2], b5:b4
||	packl4	.l2	b5, b4, b9
||	shl	.s1	a6, 8, a17
||	add2	.s2x	b19, a17, b27
	packh4	.l2	b5, b4, b5
||	ldndw	.d1t1	*+a19(a9), a17:a16
||	shl	.s1	a4, 8, a25
||	dotpu4	.m2x	b7, a4, b23
	ldndw	.d1t1	*+a19(a7), a17:a16
||	dotpu4	.m1x	a17, b9, a23
||	pack2	.l1	a4, a23, a23
||	shr2	.s2	b27, 6, b27
||	extu	.s1	a5, 22, 22, a7
||	pack2	.l2	b4, b25, b4
	dotpu4	.m1x	a6, b9, a25
||	ldndw	.d1t2	*+a19(a7), b9:b8
||	dotpu4	.m2x	b7, a25, b25
||	add2	.d2	b4, b19, b7
||	pack2	.l2	b25, b23, b25
	dotpsu4	.m1x	a8, b5, a17
||	add2	.l2x	b19, a23, b9
||	shr2	.s2	b7, 6, b7
	shr2	.s2	b9, 6, b29
||	add2	.l2	b25, b19, b25
	packh4	.l1	a17, a16, a8
||	shr2	.s2	b25, 6, b9
	packh4	.l1	a17, a16, a27
||	spacku4	.s2	b7, b9, b7
	dotpsu4	.m1	a9, a27, a4
||	pack2	.l1	a17, a25, a17
||	packh4	.l2	b9, b8, b5
||	dotpsu4	.m2x	b5, a8, b4
||	spacku4	.s2	b29, b27, b6
	dotpsu4	.m2	b4, b5, b25
||	stdw	.d2t2	b7:b6, *b21++[1]
	add2	.s2x	b19, a17, b27
	nop	1
	pack2	.l1	a4, a23, a23
||	shr2	.s2	b27, 6, b27
||	pack2	.l2	b4, b25, b4
	add2	.d2	b4, b19, b7
||	pack2	.l2	b25, b23, b25
	add2	.l2x	b19, a23, b9
||	shr2	.s2	b7, 6, b7
	shr2	.s2	b9, 6, b29
||	add2	.l2	b25, b19, b25
	shr2	.s2	b25, 6, b9
	spacku4	.s2	b7, b9, b7
	spacku4	.s2	b29, b27, b6
	stdw	.d2t2	b7:b6, *b21++[1]
.Ldone_k_hup:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	8, b15
	nop	1
.Lflat_k_hup:		; n < 5
	add	.l2	-2, b2, b17
.Lfl_k_hup:
	nop	9
	lddw	.d1t1	*+a21[3], a5:a4
	lddw	.d1t1	*+a21[1], a7:a6
	nop	3
	shru	.s1	a5, 20, a17
	shru	.s1	a7, 20, a23
||	ldndw	.d1t2	*+a19(a17), b9:b8
	extu	.s1	a7, 22, 22, a25
||	ldndw	.d1t2	*+a19(a23), b5:b4
	ldndw	.d1t2	*+a19(a25), b5:b4
	lddw	.d1t1	*a21++[4], a9:a8
||	extu	.s1	a7, 12, 22, a7
	nop	1
	extu	.s1	a5, 12, 22, a9
||	packl4	.l2	b9, b8, b7
	lddw	.d1t2	*-a21[2], b5:b4
||	packl4	.l2	b5, b4, b9
||	shl	.s1	a6, 8, a17
	packh4	.l2	b5, b4, b5
||	ldndw	.d1t1	*+a19(a9), a17:a16
||	shl	.s1	a4, 8, a25
||	dotpu4	.m2x	b7, a4, b23
	ldndw	.d1t1	*+a19(a7), a17:a16
||	dotpu4	.m1x	a17, b9, a23
||	extu	.s1	a5, 22, 22, a7
	dotpu4	.m1x	a6, b9, a25
||	ldndw	.d1t2	*+a19(a7), b9:b8
||	dotpu4	.m2x	b7, a25, b25
	dotpsu4	.m1x	a8, b5, a17
	nop	1
	packh4	.l1	a17, a16, a8
	packh4	.l1	a17, a16, a27
	dotpsu4	.m1	a9, a27, a4
||	pack2	.l1	a17, a25, a17
||	packh4	.l2	b9, b8, b5
||	dotpsu4	.m2x	b5, a8, b4
	dotpsu4	.m2	b4, b5, b25
	add2	.s2x	b19, a17, b27
	nop	1
	pack2	.l1	a4, a23, a23
||	shr2	.s2	b27, 6, b27
||	pack2	.l2	b4, b25, b4
	add2	.d2	b4, b19, b7
||	pack2	.l2	b25, b23, b25
	add2	.l2x	b19, a23, b9
||	shr2	.s2	b7, 6, b7
	shr2	.s2	b9, 6, b29
||	add2	.l2	b25, b19, b25
	shr2	.s2	b25, 6, b9
	spacku4	.s2	b7, b9, b7
	spacku4	.s2	b29, b27, b6
	stdw	.d2t2	b7:b6, *b21++[1]
||	bdec	.s2	.Lfl_k_hup, b17
	nop	5
	b	.s2	.Ldone_k_hup
	nop	5

; k_hs_y: 9 instructions, 3 cycles per iteration (the units allow 3), 7 iterations overlap
;   k: s r64 ta tb d
	.global	k_hs_y
	.section .text.k_hs_y,"ax",@progbits
	.align	5
k_hs_y:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-8, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	7, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	ldw	.d1t1	*+a0[0], a5
	ldw	.d1t1	*+a0[2], a7
||	ldw	.d2t2	*+b1[1], b5
	ldw	.d1t1	*+a0[4], a9
||	ldw	.d2t2	*+b1[3], b7
||	[b0]	b	.s2	.Lflat_k_hs_y
	nop	4
	add	.l2	-8, b2, b17
	nop	2
	ldw	.d2t1	*b7++[2], a17
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
	nop	2
	ldw	.d2t1	*b7++[2], a17
	nop	1
	ldw	.d1t2	*a7++[2], b9
	ldw	.d2t1	*b7++[2], a17
||	add	.l1	a5, a17, a17
	ldnw	.d1t2	*+a17[0], b19
	ldw	.d1t2	*a7++[2], b9
	ldw	.d2t1	*b7++[2], a17
||	add	.l1	a5, a17, a17
	ldnw	.d1t2	*+a17[0], b19
	ldw	.d1t2	*a7++[2], b9
	ldw	.d2t1	*b7++[2], a17
||	add	.l1	a5, a17, a17
||	dotpu4	.m2	b19, b9, b19
	ldnw	.d1t2	*+a17[0], b19
||	bdec	.s2	.Lloop_k_hs_y, b17
	ldw	.d1t2	*a7++[2], b9
	ldw	.d2t1	*b7++[2], a17
||	add	.l1	a5, a17, a17
||	dotpu4	.m2	b19, b9, b19
.Lloop_k_hs_y:
	ldnw	.d1t2	*+a17[0], b19
||	add	.l2	b19, b5, b19
||	bdec	.s2	.Lloop_k_hs_y, b17
	ldw	.d1t2	*a7++[2], b9
||	shru	.s2	b19, 7, b21
	ldw	.d2t1	*b7++[2], a17
||	add	.l1	a5, a17, a17
||	dotpu4	.m2	b19, b9, b19
||	stb	.d1t2	b21, *a9++[1]
; epilog
	ldnw	.d1t2	*+a17[0], b19
||	add	.l2	b19, b5, b19
	ldw	.d1t2	*a7++[2], b9
||	shru	.s2	b19, 7, b21
	add	.l1	a5, a17, a17
||	dotpu4	.m2	b19, b9, b19
||	stb	.d1t2	b21, *a9++[1]
	ldnw	.d1t2	*+a17[0], b19
||	add	.l2	b19, b5, b19
	ldw	.d1t2	*a7++[2], b9
||	shru	.s2	b19, 7, b21
	add	.l1	a5, a17, a17
||	dotpu4	.m2	b19, b9, b19
||	stb	.d1t2	b21, *a9++[1]
	ldnw	.d1t2	*+a17[0], b19
||	add	.l2	b19, b5, b19
	shru	.s2	b19, 7, b21
	dotpu4	.m2	b19, b9, b19
||	stb	.d1t2	b21, *a9++[1]
	add	.l2	b19, b5, b19
	shru	.s2	b19, 7, b21
	dotpu4	.m2	b19, b9, b19
||	stb	.d1t2	b21, *a9++[1]
	add	.l2	b19, b5, b19
	shru	.s2	b19, 7, b21
	stb	.d1t2	b21, *a9++[1]
	add	.l2	b19, b5, b19
	shru	.s2	b19, 7, b21
	stb	.d1t2	b21, *a9++[1]
.Ldone_k_hs_y:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	8, b15
	nop	1
.Lflat_k_hs_y:		; n < 7
	add	.l2	-2, b2, b17
.Lfl_k_hs_y:
	nop	2
	ldw	.d2t1	*b7++[2], a17
	nop	4
	ldw	.d1t2	*a7++[2], b9
	add	.l1	a5, a17, a17
	ldnw	.d1t2	*+a17[0], b19
	nop	4
	dotpu4	.m2	b19, b9, b19
	bdec	.s2	.Lfl_k_hs_y, b17
	nop	2
	add	.l2	b19, b5, b19
	shru	.s2	b19, 7, b21
	stb	.d1t2	b21, *a9++[1]
	b	.s2	.Ldone_k_hs_y
	nop	5

; k_hs_uv: 16 instructions, 3 cycles per iteration (the units allow 3), 8 iterations overlap
;   k: s r64 ta tb du dv
	.global	k_hs_uv
	.section .text.k_hs_uv,"ax",@progbits
	.align	5
k_hs_uv:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-8, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	8, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	ldw	.d1t1	*+a0[0], a5
||	ldw	.d2t2	*+b1[1], b7
	ldw	.d1t1	*+a0[2], a7
||	ldw	.d2t2	*+b1[3], b9
	ldw	.d1t1	*+a0[5], a9
||	ldw	.d2t2	*+b1[4], b17
||	[b0]	b	.s2	.Lflat_k_hs_uv
	nop	4
	add	.l1x	-9, b2, a19
	ldw	.d2t1	*b9++[2], a21
||	nop
||	nop
||	nop
||	nop
||	nop
	nop	2
	ldw	.d2t1	*b9++[2], a21
	nop	1
	add	.l1	a21, a21, a21
	ldw	.d2t1	*b9++[2], a21
||	add	.l1	a5, a21, a21
	ldndw	.d1t2	*+a21[0], b5:b4
	ldw	.d1t2	*a7++[2], b21
||	add	.l1	a21, a21, a21
	ldw	.d2t1	*b9++[2], a21
||	add	.l1	a5, a21, a21
	ldndw	.d1t2	*+a21[0], b5:b4
	ldw	.d1t2	*a7++[2], b21
||	add	.l1	a21, a21, a21
	ldw	.d2t1	*b9++[2], a21
||	add	.l1	a5, a21, a21
||	packh4	.l2	b5, b4, b25
	ldndw	.d1t2	*+a21[0], b5:b4
||	packl4	.l2	b5, b4, b5
||	dotpu4	.m2	b25, b21, b25
	ldw	.d1t2	*a7++[2], b21
||	add	.l1	a21, a21, a21
||	dotpu4	.m2	b5, b21, b21
	ldw	.d2t1	*b9++[2], a21
||	add	.l1	a5, a21, a21
||	packh4	.l2	b5, b4, b25
	ldndw	.d1t2	*+a21[0], b5:b4
||	packl4	.l2	b5, b4, b5
||	dotpu4	.m2	b25, b21, b25
	ldw	.d1t2	*a7++[2], b21
||	add	.l1	a21, a21, a21
||	dotpu4	.m2	b5, b21, b21
||	add	.l2	b25, b7, b19
	ldw	.d2t1	*b9++[2], a21
||	add	.l1	a5, a21, a21
||	add	.s2	b21, b7, b23
||	packh4	.l2	b5, b4, b25
||	bdec	.s1	.Lloop_k_hs_uv, a19
	ldndw	.d1t2	*+a21[0], b5:b4
||	packl4	.l2	b5, b4, b5
||	dotpu4	.m2	b25, b21, b25
	ldw	.d1t2	*a7++[2], b21
||	add	.l1	a21, a21, a21
||	dotpu4	.m2	b5, b21, b21
||	shru	.s1x	b23, 7, a17
||	add	.l2	b25, b7, b19
||	shru	.s2	b19, 7, b23
.Lloop_k_hs_uv:
	ldw	.d2t1	*b9++[2], a21
||	add	.l1	a5, a21, a21
||	add	.s2	b21, b7, b23
||	packh4	.l2	b5, b4, b25
||	stb	.d1t2	b23, *a9++[1]
||	bdec	.s1	.Lloop_k_hs_uv, a19
	ldndw	.d1t2	*+a21[0], b5:b4
||	packl4	.l2	b5, b4, b5
||	dotpu4	.m2	b25, b21, b25
	ldw	.d1t2	*a7++[2], b21
||	add	.l1	a21, a21, a21
||	dotpu4	.m2	b5, b21, b21
||	shru	.s1x	b23, 7, a17
||	stb	.d2t1	a17, *b17++[1]
||	add	.l2	b25, b7, b19
||	shru	.s2	b19, 7, b23
; epilog
	add	.l1	a5, a21, a21
||	add	.s2	b21, b7, b23
||	packh4	.l2	b5, b4, b25
||	stb	.d1t2	b23, *a9++[1]
	ldndw	.d1t2	*+a21[0], b5:b4
||	packl4	.l2	b5, b4, b5
||	dotpu4	.m2	b25, b21, b25
	ldw	.d1t2	*a7++[2], b21
||	add	.l1	a21, a21, a21
||	dotpu4	.m2	b5, b21, b21
||	shru	.s1x	b23, 7, a17
||	stb	.d2t1	a17, *b17++[1]
||	add	.l2	b25, b7, b19
||	shru	.s2	b19, 7, b23
	add	.l1	a5, a21, a21
||	add	.s2	b21, b7, b23
||	packh4	.l2	b5, b4, b25
||	stb	.d1t2	b23, *a9++[1]
	ldndw	.d1t2	*+a21[0], b5:b4
||	packl4	.l2	b5, b4, b5
||	dotpu4	.m2	b25, b21, b25
	ldw	.d1t2	*a7++[2], b21
||	dotpu4	.m2	b5, b21, b21
||	shru	.s1x	b23, 7, a17
||	stb	.d2t1	a17, *b17++[1]
||	add	.l2	b25, b7, b19
||	shru	.s2	b19, 7, b23
	add	.s2	b21, b7, b23
||	packh4	.l2	b5, b4, b25
||	stb	.d1t2	b23, *a9++[1]
	packl4	.l2	b5, b4, b5
||	dotpu4	.m2	b25, b21, b25
	dotpu4	.m2	b5, b21, b21
||	shru	.s1x	b23, 7, a17
||	stb	.d2t1	a17, *b17++[1]
||	add	.l2	b25, b7, b19
||	shru	.s2	b19, 7, b23
	add	.s2	b21, b7, b23
||	packh4	.l2	b5, b4, b25
||	stb	.d1t2	b23, *a9++[1]
	packl4	.l2	b5, b4, b5
||	dotpu4	.m2	b25, b21, b25
	dotpu4	.m2	b5, b21, b21
||	shru	.s1x	b23, 7, a17
||	stb	.d2t1	a17, *b17++[1]
||	add	.l2	b25, b7, b19
||	shru	.s2	b19, 7, b23
	add	.s2	b21, b7, b23
||	stb	.d1t2	b23, *a9++[1]
	nop	1
	shru	.s1x	b23, 7, a17
||	stb	.d2t1	a17, *b17++[1]
||	add	.l2	b25, b7, b19
||	shru	.s2	b19, 7, b23
	add	.s2	b21, b7, b23
||	stb	.d1t2	b23, *a9++[1]
	nop	1
	shru	.s1x	b23, 7, a17
||	stb	.d2t1	a17, *b17++[1]
||	shru	.s2	b19, 7, b23
	stb	.d1t2	b23, *a9++[1]
	nop	1
	stb	.d2t1	a17, *b17++[1]
.Ldone_k_hs_uv:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	8, b15
	nop	1
.Lflat_k_hs_uv:		; n < 8
	add	.l1x	-2, b2, a19
.Lfl_k_hs_uv:
	ldw	.d2t1	*b9++[2], a21
	nop	4
	add	.l1	a21, a21, a21
	add	.l1	a5, a21, a21
	ldndw	.d1t2	*+a21[0], b5:b4
	ldw	.d1t2	*a7++[2], b21
	nop	3
	packh4	.l2	b5, b4, b25
	packl4	.l2	b5, b4, b5
||	dotpu4	.m2	b25, b21, b25
	dotpu4	.m2	b5, b21, b21
	nop	2
	add	.l2	b25, b7, b19
	add	.s2	b21, b7, b23
||	bdec	.s1	.Lfl_k_hs_uv, a19
	nop	1
	shru	.s1x	b23, 7, a17
||	shru	.s2	b19, 7, b23
	stb	.d1t2	b23, *a9++[1]
	nop	1
	stb	.d2t1	a17, *b17++[1]
	b	.s2	.Ldone_k_hs_uv
	nop	5

; k_wp4: 11 instructions, 4 cycles per iteration (the units allow 4), 4 iterations overlap
;   k: w4 rnd sh off step p0 q0
	.global	k_wp4
	.section .text.k_wp4,"ax",@progbits
	.align	5
k_wp4:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-8, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	4, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	ldw	.d2t2	*+b1[0], b7
	ldw	.d1t1	*+a0[4], a5
||	ldw	.d2t2	*+b1[1], b9
	ldw	.d1t1	*+a0[5], a7
||	ldw	.d2t2	*+b1[2], b17
	ldw	.d1t1	*+a0[6], a9
||	ldw	.d2t2	*+b1[3], b19
||	[b0]	b	.s2	.Lflat_k_wp4
	nop	4
	add	.l1x	-5, b2, a17
	ldnw	.d1t2	*a7++[a5], b21
	nop	3
	ldnw	.d1t2	*a7++[a5], b21
	mpysu4	.m2	b7, b21, b5:b4
	nop	2
	ldnw	.d1t2	*a7++[a5], b21
	mpysu4	.m2	b7, b21, b5:b4
||	add2	.l2	b4, b9, b21
	shr2	.s2	b21, b17, b5
||	add2	.l2	b5, b9, b21
||	bdec	.s1	.Lloop_k_wp4, a17
	shr2	.s2	b21, b17, b21
.Lloop_k_wp4:
	ldnw	.d1t2	*a7++[a5], b21
||	add2	.s2	b5, b19, b23
||	add2	.l2	b21, b19, b25
	mpysu4	.m2	b7, b21, b5:b4
||	add2	.l2	b4, b9, b21
||	spacku4	.s2	b25, b23, b23
	shr2	.s2	b21, b17, b5
||	add2	.l2	b5, b9, b21
||	stnw	.d1t2	b23, *a9++[a5]
||	bdec	.s1	.Lloop_k_wp4, a17
	shr2	.s2	b21, b17, b21
; epilog
	add2	.s2	b5, b19, b23
||	add2	.l2	b21, b19, b25
	mpysu4	.m2	b7, b21, b5:b4
||	add2	.l2	b4, b9, b21
||	spacku4	.s2	b25, b23, b23
	shr2	.s2	b21, b17, b5
||	add2	.l2	b5, b9, b21
||	stnw	.d1t2	b23, *a9++[a5]
	shr2	.s2	b21, b17, b21
	add2	.s2	b5, b19, b23
||	add2	.l2	b21, b19, b25
	add2	.l2	b4, b9, b21
||	spacku4	.s2	b25, b23, b23
	shr2	.s2	b21, b17, b5
||	add2	.l2	b5, b9, b21
||	stnw	.d1t2	b23, *a9++[a5]
	shr2	.s2	b21, b17, b21
	add2	.s2	b5, b19, b23
||	add2	.l2	b21, b19, b25
	spacku4	.s2	b25, b23, b23
	stnw	.d1t2	b23, *a9++[a5]
.Ldone_k_wp4:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	8, b15
	nop	1
.Lflat_k_wp4:		; n < 4
	add	.l1x	-2, b2, a17
.Lfl_k_wp4:
	ldnw	.d1t2	*a7++[a5], b21
	nop	4
	mpysu4	.m2	b7, b21, b5:b4
	nop	3
	add2	.l2	b4, b9, b21
||	bdec	.s1	.Lfl_k_wp4, a17
	shr2	.s2	b21, b17, b5
||	add2	.l2	b5, b9, b21
	shr2	.s2	b21, b17, b21
	add2	.s2	b5, b19, b23
||	add2	.l2	b21, b19, b25
	spacku4	.s2	b25, b23, b23
	stnw	.d1t2	b23, *a9++[a5]
	b	.s2	.Ldone_k_wp4
	nop	5

; k_wp8: 19 instructions, 4 cycles per iteration (the units allow 4), 5 iterations overlap
;   k: w4 rnd sh off step p0 q0
	.global	k_wp8
	.section .text.k_wp8,"ax",@progbits
	.align	5
k_wp8:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-8, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	5, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	ldw	.d1t1	*+a0[0], a25
	ldw	.d1t1	*+a0[1], a27
	ldw	.d1t1	*+a0[2], a23
||	ldw	.d2t2	*+b1[0], b21
	ldw	.d1t1	*+a0[4], a17
||	ldw	.d2t2	*+b1[1], b19
	ldw	.d1t1	*+a0[5], a19
||	ldw	.d2t2	*+b1[2], b9
	ldw	.d1t1	*+a0[6], a21
||	ldw	.d2t2	*+b1[3], b17
||	[b0]	b	.s2	.Lflat_k_wp8
	nop	4
	add	.l1x	-6, b2, a9
	nop	2
	ldndw	.d1t1	*a19++[a17], a5:a4
||	nop
||	nop
||	nop
	nop	3
	ldndw	.d1t1	*a19++[a17], a5:a4
	mpysu4	.m1	a25, a4, a7:a6
	nop	2
	ldndw	.d1t1	*a19++[a17], a5:a4
||	mpysu4	.m2x	b21, a5, b5:b4
	mpysu4	.m1	a25, a4, a7:a6
||	add2	.l1	a6, a27, a31
	shr2	.s1	a31, a23, a31
||	add2	.l1	a7, a27, a29
	shr2	.s1	a29, a23, a29
	ldndw	.d1t1	*a19++[a17], a5:a4
||	mpysu4	.m2x	b21, a5, b5:b4
||	add2	.l2	b5, b19, b5
||	bdec	.s1	.Lloop_k_wp8, a9
	mpysu4	.m1	a25, a4, a7:a6
||	add2	.l1	a6, a27, a31
||	add2	.l2x	b17, a31, b5
||	add2	.d2	b4, b19, b23
||	shr2	.s2	b5, b9, b7
.Lloop_k_wp8:
	shr2	.s1	a31, a23, a31
||	add2	.l1	a7, a27, a29
||	add2	.l2x	b17, a29, b23
||	shr2	.s2	b23, b9, b25
	shr2	.s1	a29, a23, a29
||	spacku4	.s2	b23, b5, b6
||	add2	.l2	b25, b17, b7
||	add2	.d2	b7, b17, b23
	ldndw	.d1t1	*a19++[a17], a5:a4
||	mpysu4	.m2x	b21, a5, b5:b4
||	add2	.l2	b5, b19, b5
||	spacku4	.s2	b23, b7, b7
||	bdec	.s1	.Lloop_k_wp8, a9
	mpysu4	.m1	a25, a4, a7:a6
||	add2	.l1	a6, a27, a31
||	add2	.l2x	b17, a31, b5
||	add2	.d2	b4, b19, b23
||	shr2	.s2	b5, b9, b7
||	stndw	.d1t2	b7:b6, *a21++[a17]
; epilog
	shr2	.s1	a31, a23, a31
||	add2	.l1	a7, a27, a29
||	add2	.l2x	b17, a29, b23
||	shr2	.s2	b23, b9, b25
	shr2	.s1	a29, a23, a29
||	spacku4	.s2	b23, b5, b6
||	add2	.l2	b25, b17, b7
||	add2	.d2	b7, b17, b23
	mpysu4	.m2x	b21, a5, b5:b4
||	add2	.l2	b5, b19, b5
||	spacku4	.s2	b23, b7, b7
	mpysu4	.m1	a25, a4, a7:a6
||	add2	.l1	a6, a27, a31
||	add2	.l2x	b17, a31, b5
||	add2	.d2	b4, b19, b23
||	shr2	.s2	b5, b9, b7
||	stndw	.d1t2	b7:b6, *a21++[a17]
	shr2	.s1	a31, a23, a31
||	add2	.l1	a7, a27, a29
||	add2	.l2x	b17, a29, b23
||	shr2	.s2	b23, b9, b25
	shr2	.s1	a29, a23, a29
||	spacku4	.s2	b23, b5, b6
||	add2	.l2	b25, b17, b7
||	add2	.d2	b7, b17, b23
	mpysu4	.m2x	b21, a5, b5:b4
||	add2	.l2	b5, b19, b5
||	spacku4	.s2	b23, b7, b7
	add2	.l1	a6, a27, a31
||	add2	.l2x	b17, a31, b5
||	add2	.d2	b4, b19, b23
||	shr2	.s2	b5, b9, b7
||	stndw	.d1t2	b7:b6, *a21++[a17]
	shr2	.s1	a31, a23, a31
||	add2	.l1	a7, a27, a29
||	add2	.l2x	b17, a29, b23
||	shr2	.s2	b23, b9, b25
	shr2	.s1	a29, a23, a29
||	spacku4	.s2	b23, b5, b6
||	add2	.l2	b25, b17, b7
||	add2	.d2	b7, b17, b23
	add2	.l2	b5, b19, b5
||	spacku4	.s2	b23, b7, b7
	add2	.l2x	b17, a31, b5
||	add2	.d2	b4, b19, b23
||	shr2	.s2	b5, b9, b7
||	stndw	.d1t2	b7:b6, *a21++[a17]
	add2	.l2x	b17, a29, b23
||	shr2	.s2	b23, b9, b25
	spacku4	.s2	b23, b5, b6
||	add2	.l2	b25, b17, b7
||	add2	.d2	b7, b17, b23
	spacku4	.s2	b23, b7, b7
	stndw	.d1t2	b7:b6, *a21++[a17]
.Ldone_k_wp8:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	8, b15
	nop	1
.Lflat_k_wp8:		; n < 5
	add	.l1x	-2, b2, a9
.Lfl_k_wp8:
	nop	2
	ldndw	.d1t1	*a19++[a17], a5:a4
	nop	4
	mpysu4	.m1	a25, a4, a7:a6
	nop	2
	mpysu4	.m2x	b21, a5, b5:b4
	add2	.l1	a6, a27, a31
	shr2	.s1	a31, a23, a31
||	add2	.l1	a7, a27, a29
	shr2	.s1	a29, a23, a29
	add2	.l2	b5, b19, b5
||	bdec	.s1	.Lfl_k_wp8, a9
	add2	.l2x	b17, a31, b5
||	add2	.d2	b4, b19, b23
||	shr2	.s2	b5, b9, b7
	add2	.l2x	b17, a29, b23
||	shr2	.s2	b23, b9, b25
	spacku4	.s2	b23, b5, b6
||	add2	.l2	b25, b17, b7
||	add2	.d2	b7, b17, b23
	spacku4	.s2	b23, b7, b7
	stndw	.d1t2	b7:b6, *a21++[a17]
	b	.s2	.Ldone_k_wp8
	nop	5

; k_wp16: 37 instructions, 7 cycles per iteration (the units allow 7), 3 iterations overlap
;   k: w4 rnd sh off step p0 q0 p1 q1
	.global	k_wp16
	.section .text.k_wp16,"ax",@progbits
	.align	5
k_wp16:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-8, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	3, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	ldw	.d1t1	*+a0[0], a9
||	ldw	.d2t2	*+b1[0], b21
	ldw	.d1t1	*+a0[1], a25
||	ldw	.d2t2	*+b1[1], b23
	ldw	.d1t1	*+a0[2], a27
||	ldw	.d2t2	*+b1[2], b27
	ldw	.d1t1	*+a0[3], a17
||	ldw	.d2t2	*+b1[3], b19
	ldw	.d1t1	*+a0[4], a23
||	ldw	.d2t2	*+b1[4], b25
	ldw	.d1t1	*+a0[5], a19
||	ldw	.d2t2	*+b1[6], b9
	ldw	.d1t1	*+a0[7], a21
||	ldw	.d2t2	*+b1[8], b17
||	[b0]	b	.s2	.Lflat_k_wp16
	nop	4
	add	.l1x	-4, b2, a29
	ldndw	.d1t2	*a21++[a23], b5:b4
||	nop
	ldndw	.d1t1	*a19++[a23], a5:a4
	nop	4
	mpysu4	.m1	a9, a5, a7:a6
||	mpysu4	.m2	b21, b5, b7:b6
	mpysu4	.m1	a9, a4, a7:a6
||	ldndw	.d1t2	*a21++[a23], b5:b4
	ldndw	.d1t1	*a19++[a23], a5:a4
||	mpysu4	.m2	b21, b4, b7:b6
	nop	1
	add2	.d1	a6, a25, a31
||	add2	.l1	a7, a25, a3
||	add2	.l2	b6, b23, b5
||	add2	.s2	b7, b23, b29
	add2	.l1	a6, a25, a5
||	shr2	.s1	a3, a27, a3
||	shr2	.s2	b5, b27, b31
	shr2	.s1	a5, a27, a3
||	add2	.l1	a7, a25, a1
||	add2	.d1	a3, a17, a7
||	add2	.l2	b7, b23, b29
||	shr2	.s2	b29, b27, b7
	shr2	.s1	a1, a27, a5
||	mpysu4	.m1	a9, a5, a7:a6
||	add2	.d2	b6, b23, b31
||	shr2	.s2	b29, b27, b29
||	mpysu4	.m2	b21, b5, b7:b6
||	add2	.l2	b31, b19, b5
.Lloop_k_wp16:
	mpysu4	.m1	a9, a4, a7:a6
||	shr2	.s1	a31, a27, a31
||	ldndw	.d1t2	*a21++[a23], b5:b4
||	shr2	.s2	b31, b27, b29
||	add2	.l2	b29, b19, b7
||	add2	.d2	b7, b19, b31
	ldndw	.d1t1	*a19++[a23], a5:a4
||	add2	.l1	a31, a17, a31
||	mpysu4	.m2	b21, b4, b7:b6
||	add2	.l2	b29, b19, b29
||	spacku4	.s2	b31, b5, b5
||	bdec	.s1	.Lloop_k_wp16, a29
	add2	.d1	a3, a17, a3
||	add2	.l1	a5, a17, a31
||	spacku4	.s1	a7, a31, a5
||	spacku4	.s2	b7, b29, b4
	spacku4	.s1	a31, a3, a4
||	add2	.d1	a6, a25, a31
||	add2	.l1	a7, a25, a3
||	add2	.l2	b6, b23, b5
||	add2	.s2	b7, b23, b29
||	stndw	.d2t2	b5:b4, *b17++[b25]
	add2	.l1	a6, a25, a5
||	shr2	.s1	a3, a27, a3
||	stndw	.d2t1	a5:a4, *b9++[b25]
||	shr2	.s2	b5, b27, b31
	shr2	.s1	a5, a27, a3
||	add2	.l1	a7, a25, a1
||	add2	.d1	a3, a17, a7
||	add2	.l2	b7, b23, b29
||	shr2	.s2	b29, b27, b7
	shr2	.s1	a1, a27, a5
||	mpysu4	.m1	a9, a5, a7:a6
||	add2	.d2	b6, b23, b31
||	shr2	.s2	b29, b27, b29
||	mpysu4	.m2	b21, b5, b7:b6
||	add2	.l2	b31, b19, b5
; epilog
	mpysu4	.m1	a9, a4, a7:a6
||	shr2	.s1	a31, a27, a31
||	shr2	.s2	b31, b27, b29
||	add2	.l2	b29, b19, b7
||	add2	.d2	b7, b19, b31
	add2	.l1	a31, a17, a31
||	mpysu4	.m2	b21, b4, b7:b6
||	add2	.l2	b29, b19, b29
||	spacku4	.s2	b31, b5, b5
	add2	.d1	a3, a17, a3
||	add2	.l1	a5, a17, a31
||	spacku4	.s1	a7, a31, a5
||	spacku4	.s2	b7, b29, b4
	spacku4	.s1	a31, a3, a4
||	add2	.d1	a6, a25, a31
||	add2	.l1	a7, a25, a3
||	add2	.l2	b6, b23, b5
||	add2	.s2	b7, b23, b29
||	stndw	.d2t2	b5:b4, *b17++[b25]
	add2	.l1	a6, a25, a5
||	shr2	.s1	a3, a27, a3
||	stndw	.d2t1	a5:a4, *b9++[b25]
||	shr2	.s2	b5, b27, b31
	shr2	.s1	a5, a27, a3
||	add2	.l1	a7, a25, a1
||	add2	.d1	a3, a17, a7
||	add2	.l2	b7, b23, b29
||	shr2	.s2	b29, b27, b7
	shr2	.s1	a1, a27, a5
||	add2	.d2	b6, b23, b31
||	shr2	.s2	b29, b27, b29
||	add2	.l2	b31, b19, b5
	shr2	.s1	a31, a27, a31
||	shr2	.s2	b31, b27, b29
||	add2	.l2	b29, b19, b7
||	add2	.d2	b7, b19, b31
	add2	.l1	a31, a17, a31
||	add2	.l2	b29, b19, b29
||	spacku4	.s2	b31, b5, b5
	add2	.d1	a3, a17, a3
||	add2	.l1	a5, a17, a31
||	spacku4	.s1	a7, a31, a5
||	spacku4	.s2	b7, b29, b4
	spacku4	.s1	a31, a3, a4
||	stndw	.d2t2	b5:b4, *b17++[b25]
	stndw	.d2t1	a5:a4, *b9++[b25]
.Ldone_k_wp16:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	8, b15
	nop	1
.Lflat_k_wp16:		; n < 3
	add	.l1x	-2, b2, a29
.Lfl_k_wp16:
	ldndw	.d1t2	*a21++[a23], b5:b4
	ldndw	.d1t1	*a19++[a23], a5:a4
	nop	4
	mpysu4	.m1	a9, a5, a7:a6
||	mpysu4	.m2	b21, b5, b7:b6
	mpysu4	.m1	a9, a4, a7:a6
	mpysu4	.m2	b21, b4, b7:b6
	nop	1
	add2	.d1	a6, a25, a31
||	add2	.l1	a7, a25, a3
||	add2	.l2	b6, b23, b5
||	add2	.s2	b7, b23, b29
	add2	.l1	a6, a25, a5
||	shr2	.s1	a3, a27, a3
||	shr2	.s2	b5, b27, b31
	shr2	.s1	a5, a27, a3
||	add2	.l1	a7, a25, a1
||	add2	.d1	a3, a17, a7
||	add2	.l2	b7, b23, b29
||	shr2	.s2	b29, b27, b7
	shr2	.s1	a1, a27, a5
||	add2	.d2	b6, b23, b31
||	shr2	.s2	b29, b27, b29
||	add2	.l2	b31, b19, b5
	shr2	.s1	a31, a27, a31
||	shr2	.s2	b31, b27, b29
||	add2	.l2	b29, b19, b7
||	add2	.d2	b7, b19, b31
	add2	.l1	a31, a17, a31
||	add2	.l2	b29, b19, b29
||	spacku4	.s2	b31, b5, b5
||	bdec	.s1	.Lfl_k_wp16, a29
	add2	.d1	a3, a17, a3
||	add2	.l1	a5, a17, a31
||	spacku4	.s1	a7, a31, a5
||	spacku4	.s2	b7, b29, b4
	spacku4	.s1	a31, a3, a4
||	stndw	.d2t2	b5:b4, *b17++[b25]
	stndw	.d2t1	a5:a4, *b9++[b25]
	nop	2
	b	.s2	.Ldone_k_wp16
	nop	5

; k_sum: 12 instructions, 3 cycles per iteration (the units allow 3), 4 iterations overlap
;   k: pa pb pc h0 h1 h2 h3
	.global	k_sum
	.section .text.k_sum,"ax",@progbits
	.align	5
k_sum:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-8, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	4, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	ldw	.d2t2	*+b1[0], b7
	ldw	.d2t2	*+b1[1], b9
	ldw	.d2t2	*+b1[2], b17
	ldw	.d1t1	*+a0[4], a7
||	ldw	.d2t2	*+b1[3], b19
	ldw	.d1t1	*+a0[6], a9
||	ldw	.d2t2	*+b1[5], b21
||	[b0]	b	.s2	.Lflat_k_sum
	nop	4
	add	.l2	-5, b2, b23
	nop	2
	ldndw	.d2t1	*b7++[1], a5:a4
||	nop
	ldndw	.d2t2	*b9++[1], b5:b4
	ldndw	.d2t1	*b17++[1], a5:a4
	ldndw	.d2t1	*b7++[1], a5:a4
	ldndw	.d2t2	*b9++[1], b5:b4
||	bdec	.s2	.Lloop_k_sum, b23
	ldndw	.d2t1	*b17++[1], a5:a4
	ldndw	.d2t1	*b7++[1], a5:a4
||	add	.l2x	b5, a4, b5
||	add	.l1x	a5, b4, a17
.Lloop_k_sum:
	ldndw	.d2t2	*b9++[1], b5:b4
||	add	.l2x	b5, a4, b5
||	add	.l1	a17, a5, a17
||	bdec	.s2	.Lloop_k_sum, b23
	ldndw	.d2t1	*b17++[1], a5:a4
||	add	.l2	b19, b5, b19
||	add	.l1	a7, a17, a7
	ldndw	.d2t1	*b7++[1], a5:a4
||	add	.l2x	b5, a4, b5
||	add	.s2	b21, b19, b21
||	add	.l1x	a5, b4, a17
||	add	.s1	a9, a7, a9
; epilog
	ldndw	.d2t2	*b9++[1], b5:b4
||	add	.l2x	b5, a4, b5
||	add	.l1	a17, a5, a17
	ldndw	.d2t1	*b17++[1], a5:a4
||	add	.l2	b19, b5, b19
||	add	.l1	a7, a17, a7
	add	.l2x	b5, a4, b5
||	add	.s2	b21, b19, b21
||	add	.l1x	a5, b4, a17
||	add	.s1	a9, a7, a9
	add	.l2x	b5, a4, b5
||	add	.l1	a17, a5, a17
	add	.l2	b19, b5, b19
||	add	.l1	a7, a17, a7
	add	.l2x	b5, a4, b5
||	add	.s2	b21, b19, b21
||	add	.l1x	a5, b4, a17
||	add	.s1	a9, a7, a9
	add	.l2x	b5, a4, b5
||	add	.l1	a17, a5, a17
	add	.l2	b19, b5, b19
||	add	.l1	a7, a17, a7
	add	.s2	b21, b19, b21
||	add	.s1	a9, a7, a9
.Ldone_k_sum:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	stw	.d2t2	b19, *+b2[3]
	stw	.d2t1	a7, *+b2[4]
	stw	.d2t2	b21, *+b2[5]
	stw	.d2t1	a9, *+b2[6]
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	8, b15
	nop	1
.Lflat_k_sum:		; n < 4
	add	.l2	-2, b2, b23
.Lfl_k_sum:
	nop	2
	ldndw	.d2t1	*b7++[1], a5:a4
	ldndw	.d2t2	*b9++[1], b5:b4
	ldndw	.d2t1	*b17++[1], a5:a4
	nop	1
	bdec	.s2	.Lfl_k_sum, b23
	nop	1
	add	.l2x	b5, a4, b5
||	add	.l1x	a5, b4, a17
	add	.l2x	b5, a4, b5
||	add	.l1	a17, a5, a17
	add	.l2	b19, b5, b19
||	add	.l1	a7, a17, a7
	add	.s2	b21, b19, b21
||	add	.s1	a9, a7, a9
	b	.s2	.Ldone_k_sum
	nop	5

; k_copy8: 3 instructions, 2 cycles per iteration (the units allow 2), 3 iterations overlap
;   k: s d
	.global	k_copy8
	.section .text.k_copy8,"ax",@progbits
	.align	5
k_copy8:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-8, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	3, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	ldw	.d2t2	*+b1[0], b5
	ldw	.d2t2	*+b1[1], b7
||	[b0]	b	.s2	.Lflat_k_copy8
	nop	4
	add	.l1x	-4, b2, a7
	ldndw	.d2t1	*b5++[1], a5:a4
||	bdec	.s1	.Lloop_k_copy8, a7
||	nop
||	nop
||	nop
	nop	1
	ldndw	.d2t1	*b5++[1], a5:a4
||	bdec	.s1	.Lloop_k_copy8, a7
	nop	1
.Lloop_k_copy8:
	ldndw	.d2t1	*b5++[1], a5:a4
||	bdec	.s1	.Lloop_k_copy8, a7
	stndw	.d2t1	a5:a4, *b7++[1]
; epilog
	nop	1
	stndw	.d2t1	a5:a4, *b7++[1]
	nop	1
	stndw	.d2t1	a5:a4, *b7++[1]
.Ldone_k_copy8:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	8, b15
	nop	1
.Lflat_k_copy8:		; n < 3
	add	.l1x	-2, b2, a7
.Lfl_k_copy8:
	ldndw	.d2t1	*b5++[1], a5:a4
||	bdec	.s1	.Lfl_k_copy8, a7
	nop	4
	stndw	.d2t1	a5:a4, *b7++[1]
	b	.s2	.Ldone_k_copy8
	nop	5

; k_set64: 11 instructions, 8 cycles per iteration (the units allow 8), 2 iterations overlap
;   k: v d
	.global	k_set64
	.section .text.k_set64,"ax",@progbits
	.align	5
k_set64:
	mv	.s1	a4, a0
||	mv	.l2x	a4, b1
||	mvc	.s2	csr, b2
	and	.l2	-2, b2, b5
||	addk	.s2	-8, b15
	mvc	.s2	b5, csr
||	stw	.d2t2	b2, *+b15[1]
	mv	.s2	b4, b2
||	cmpgt	.l2	2, b4, b0
||	stw	.d2t1	a0, *+b15[2]
	ldw	.d1t1	*+a0[0], a7
||	ldw	.d2t2	*+b1[1], b5
||	[b0]	b	.s2	.Lflat_k_set64
	nop	4
	add	.l1x	-3, b2, a9
	nop	7
	mv	.l1	a7, a4
||	mv	.s1	a7, a5
||	nop
||	nop
||	nop
||	nop
||	nop
||	nop
.Lloop_k_set64:
	stndw	.d2t1	a5:a4, *+b5[1]
	stndw	.d2t1	a5:a4, *+b5[3]
	stndw	.d2t1	a5:a4, *+b5[4]
||	bdec	.s1	.Lloop_k_set64, a9
	stndw	.d2t1	a5:a4, *b5++[8]
	stndw	.d2t1	a5:a4, *-b5[2]
	stndw	.d2t1	a5:a4, *-b5[6]
	stndw	.d2t1	a5:a4, *-b5[3]
	mv	.l1	a7, a4
||	mv	.s1	a7, a5
||	stndw	.d2t1	a5:a4, *-b5[1]
; epilog
	stndw	.d2t1	a5:a4, *+b5[1]
	stndw	.d2t1	a5:a4, *+b5[3]
	stndw	.d2t1	a5:a4, *+b5[4]
	stndw	.d2t1	a5:a4, *b5++[8]
	stndw	.d2t1	a5:a4, *-b5[2]
	stndw	.d2t1	a5:a4, *-b5[6]
	stndw	.d2t1	a5:a4, *-b5[3]
	stndw	.d2t1	a5:a4, *-b5[1]
.Ldone_k_set64:
	ldw	.d2t2	*+b15[2], b2
	nop	4
	ldw	.d2t2	*+b15[1], b2
	nop	1
	b	.s2	b3
	nop	2
	mvc	.s2	b2, csr
	addk	.s2	8, b15
	nop	1
.Lflat_k_set64:		; n < 2
	add	.l1x	-2, b2, a9
.Lfl_k_set64:
	nop	7
	mv	.l1	a7, a4
||	mv	.s1	a7, a5
	stndw	.d2t1	a5:a4, *+b5[1]
	stndw	.d2t1	a5:a4, *+b5[3]
	stndw	.d2t1	a5:a4, *+b5[4]
||	bdec	.s1	.Lfl_k_set64, a9
	stndw	.d2t1	a5:a4, *b5++[8]
	stndw	.d2t1	a5:a4, *-b5[2]
	stndw	.d2t1	a5:a4, *-b5[6]
	stndw	.d2t1	a5:a4, *-b5[3]
	stndw	.d2t1	a5:a4, *-b5[1]
	b	.s2	.Ldone_k_set64
	nop	5
