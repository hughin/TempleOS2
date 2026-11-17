; context_switch.s
; void switch_context(uint32_t *old_esp_save, uint32_t new_esp);
global switch_context

switch_context:
    mov eax, [esp + 4]      ; where to save the old esp
    mov edx, [esp + 8]      ; the new esp

    push ebp                ; save callee-saved registers on the OLD stack
    push ebx
    push esi
    push edi

    mov [eax], esp          ; remember where the old stack ended
    mov esp, edx            ; --- the switch: we are now on the new stack ---

    pop edi                 ; restore the NEW process's registers
    pop esi
    pop ebx
    pop ebp
    ret                     ; return into whatever the new stack says