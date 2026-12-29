; Exchange of the cumulus clouds in blocks. Nothing in the retail modules calls these functions.

; Far entry for cumulus export. Returns the registers of ExportCumulus.
; FUNCTION: MAIN 0x20938cfc
TransferCumulus PROC
    call    ExportCumulus
    retf
TransferCumulus ENDP

; BX supplies the block and CF signals a prior failure. AX returns the
; transfer status. A matching block also sets EDI to the status word and
; ECX to its size in bytes. CF stays set.
; FUNCTION: MAIN 0x20938d02
ImportCumulus PROC
    mov     ax, IMPORT_BLOCK
    jb      done
    cmp     bx, CUMULUS_BLOCK

    ; STC forces failure at the first field even for the right block.
    ; The later fields and grid reset are unreachable.
    stc
    jne     done
    TransferField edi, g_cumulusStatus, IMPORT_FIELD
    jb      done
    cmp     g_cumulusStatus, 0
    jne     complete
    TransferField edi, g_cloudSeedPairs, IMPORT_FIELD
    jb      done
    TransferField edi, g_cumulusOrigin, IMPORT_FIELD
    jb      done
    mov     g_gridDelay, IMPORT_DELAY
    mov     g_resetCumulus, 1

complete:
    mov     ax, IMPORT_DONE

done:
    ret
ImportCumulus ENDP

; For active cumulus return AX status, BX block, ECX byte count, DX width
; and ESI data address. Inactive clouds preserve these registers.
; Clobbers EDI.
; FUNCTION: MAIN 0x20938d64
ExportCumulus PROC
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.visual_cloud_cumulus.active, 0
    je      done

    ; The active test already cleared carry. No transfer intervenes
    ; between the field descriptors, so only the last one survives.
    mov     bx, CUMULUS_BLOCK
    mov     ecx, SIZEOF g_cumulusStatus + SIZEOF g_cloudSeedPairs + SIZEOF g_cumulusOrigin
    mov     dx, TRANSFER_WIDTH
    mov     ax, EXPORT_BLOCK
    jb      done
    mov     ax, 0
    mov     g_cumulusStatus, ax
    TransferField esi, g_cumulusStatus, EXPORT_FIELD
    jb      complete
    TransferField esi, g_cloudSeedPairs, EXPORT_FIELD
    jb      complete
    TransferField esi, g_cumulusOrigin, EXPORT_FIELD

complete:
    mov     ax, EXPORT_DONE

done:
    ret
ExportCumulus ENDP
