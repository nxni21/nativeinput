/* Win64 entry. Preserve argument registers and leave stack arguments in place.
   Each Rust callback may replace the second argument. */
.text
.hidden originals
.hidden callbacks
.macro bridge i
.global entry\i
.hidden entry\i
entry\i:
 sub $168,%rsp
 mov %rcx,32(%rsp)
 mov %rdx,40(%rsp)
 mov %r8,48(%rsp)
 mov %r9,56(%rsp)
 movaps %xmm0,64(%rsp)
 movaps %xmm1,80(%rsp)
 movaps %xmm2,96(%rsp)
 movaps %xmm3,112(%rsp)
 movaps %xmm4,128(%rsp)
 movaps %xmm5,144(%rsp)
 lea 32(%rsp),%rcx
 call *callbacks+8*\i(%rip)
 movaps 64(%rsp),%xmm0
 movaps 80(%rsp),%xmm1
 movaps 96(%rsp),%xmm2
 movaps 112(%rsp),%xmm3
 movaps 128(%rsp),%xmm4
 movaps 144(%rsp),%xmm5
 mov 32(%rsp),%rcx
 mov 40(%rsp),%rdx
 mov 48(%rsp),%r8
 mov 56(%rsp),%r9
 add $168,%rsp
 jmp *originals+8*\i(%rip)
.endm
.irp n,0,1,2,3,4,5,6,7,8
bridge \n
.endr
.section .note.GNU-stack,"",@progbits
