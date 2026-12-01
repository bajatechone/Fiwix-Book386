.if !DOS
 cmpw $1, first_case
 ja skip_1
 cmpw $1, last_case
 jb skip_1
.endif
 fninit
 call clear_payload
 movw $1, record
body_1:
 fldcw cw_000
 fldl double_a
 fadds single
end_1:
 call emit
skip_1:
.if !DOS
 cmpw $2, first_case
 ja skip_2
 cmpw $2, last_case
 jb skip_2
.endif
 fninit
 call clear_payload
 movw $2, record
body_2:
 fldcw cw_000
 fldl double_a
 fmuls single
end_2:
 call emit
skip_2:
.if !DOS
 cmpw $3, first_case
 ja skip_3
 cmpw $3, last_case
 jb skip_3
.endif
 fninit
 call clear_payload
 movw $3, record
body_3:
 fldcw cw_000
 fldl double_a
 fcoms single
end_3:
 call emit
skip_3:
.if !DOS
 cmpw $4, first_case
 ja skip_4
 cmpw $4, last_case
 jb skip_4
.endif
 fninit
 call clear_payload
 movw $4, record
body_4:
 fldcw cw_000
 fldl double_a
 fcomps single
end_4:
 call emit
skip_4:
.if !DOS
 cmpw $5, first_case
 ja skip_5
 cmpw $5, last_case
 jb skip_5
.endif
 fninit
 call clear_payload
 movw $5, record
body_5:
 fldcw cw_000
 fldl double_a
 fsubs single
end_5:
 call emit
skip_5:
.if !DOS
 cmpw $6, first_case
 ja skip_6
 cmpw $6, last_case
 jb skip_6
.endif
 fninit
 call clear_payload
 movw $6, record
body_6:
 fldcw cw_000
 fldl double_a
 fsubrs single
end_6:
 call emit
skip_6:
.if !DOS
 cmpw $7, first_case
 ja skip_7
 cmpw $7, last_case
 jb skip_7
.endif
 fninit
 call clear_payload
 movw $7, record
body_7:
 fldcw cw_000
 fldl double_a
 fdivs single
end_7:
 call emit
skip_7:
.if !DOS
 cmpw $8, first_case
 ja skip_8
 cmpw $8, last_case
 jb skip_8
.endif
 fninit
 call clear_payload
 movw $8, record
body_8:
 fldcw cw_000
 fldl double_a
 fdivrs single
end_8:
 call emit
skip_8:
.if !DOS
 cmpw $9, first_case
 ja skip_9
 cmpw $9, last_case
 jb skip_9
.endif
 fninit
 call clear_payload
 movw $9, record
body_9:
 fldcw cw_000
 fldl double_a
 faddl double
end_9:
 call emit
skip_9:
.if !DOS
 cmpw $10, first_case
 ja skip_10
 cmpw $10, last_case
 jb skip_10
.endif
 fninit
 call clear_payload
 movw $10, record
body_10:
 fldcw cw_000
 fldl double_a
 fmull double
end_10:
 call emit
skip_10:
.if !DOS
 cmpw $11, first_case
 ja skip_11
 cmpw $11, last_case
 jb skip_11
.endif
 fninit
 call clear_payload
 movw $11, record
body_11:
 fldcw cw_000
 fldl double_a
 fcoml double
end_11:
 call emit
skip_11:
.if !DOS
 cmpw $12, first_case
 ja skip_12
 cmpw $12, last_case
 jb skip_12
.endif
 fninit
 call clear_payload
 movw $12, record
body_12:
 fldcw cw_000
 fldl double_a
 fcompl double
end_12:
 call emit
skip_12:
.if !DOS
 cmpw $13, first_case
 ja skip_13
 cmpw $13, last_case
 jb skip_13
.endif
 fninit
 call clear_payload
 movw $13, record
body_13:
 fldcw cw_000
 fldl double_a
 fsubl double
end_13:
 call emit
skip_13:
.if !DOS
 cmpw $14, first_case
 ja skip_14
 cmpw $14, last_case
 jb skip_14
.endif
 fninit
 call clear_payload
 movw $14, record
body_14:
 fldcw cw_000
 fldl double_a
 fsubrl double
end_14:
 call emit
skip_14:
.if !DOS
 cmpw $15, first_case
 ja skip_15
 cmpw $15, last_case
 jb skip_15
.endif
 fninit
 call clear_payload
 movw $15, record
body_15:
 fldcw cw_000
 fldl double_a
 fdivl double
end_15:
 call emit
skip_15:
.if !DOS
 cmpw $16, first_case
 ja skip_16
 cmpw $16, last_case
 jb skip_16
.endif
 fninit
 call clear_payload
 movw $16, record
body_16:
 fldcw cw_000
 fldl double_a
 fdivrl double
end_16:
 call emit
skip_16:
.if !DOS
 cmpw $17, first_case
 ja skip_17
 cmpw $17, last_case
 jb skip_17
.endif
 fninit
 call clear_payload
 movw $17, record
body_17:
 fldcw cw_000
 fldl double_a
 fiaddl int32
end_17:
 call emit
skip_17:
.if !DOS
 cmpw $18, first_case
 ja skip_18
 cmpw $18, last_case
 jb skip_18
.endif
 fninit
 call clear_payload
 movw $18, record
body_18:
 fldcw cw_000
 fldl double_a
 fimull int32
end_18:
 call emit
skip_18:
.if !DOS
 cmpw $19, first_case
 ja skip_19
 cmpw $19, last_case
 jb skip_19
.endif
 fninit
 call clear_payload
 movw $19, record
body_19:
 fldcw cw_000
 fldl double_a
 ficoml int32
end_19:
 call emit
skip_19:
.if !DOS
 cmpw $20, first_case
 ja skip_20
 cmpw $20, last_case
 jb skip_20
.endif
 fninit
 call clear_payload
 movw $20, record
body_20:
 fldcw cw_000
 fldl double_a
 ficompl int32
end_20:
 call emit
skip_20:
.if !DOS
 cmpw $21, first_case
 ja skip_21
 cmpw $21, last_case
 jb skip_21
.endif
 fninit
 call clear_payload
 movw $21, record
body_21:
 fldcw cw_000
 fldl double_a
 fisubl int32
end_21:
 call emit
skip_21:
.if !DOS
 cmpw $22, first_case
 ja skip_22
 cmpw $22, last_case
 jb skip_22
.endif
 fninit
 call clear_payload
 movw $22, record
body_22:
 fldcw cw_000
 fldl double_a
 fisubrl int32
end_22:
 call emit
skip_22:
.if !DOS
 cmpw $23, first_case
 ja skip_23
 cmpw $23, last_case
 jb skip_23
.endif
 fninit
 call clear_payload
 movw $23, record
body_23:
 fldcw cw_000
 fldl double_a
 fidivl int32
end_23:
 call emit
skip_23:
.if !DOS
 cmpw $24, first_case
 ja skip_24
 cmpw $24, last_case
 jb skip_24
.endif
 fninit
 call clear_payload
 movw $24, record
body_24:
 fldcw cw_000
 fldl double_a
 fidivrl int32
end_24:
 call emit
skip_24:
.if !DOS
 cmpw $25, first_case
 ja skip_25
 cmpw $25, last_case
 jb skip_25
.endif
 fninit
 call clear_payload
 movw $25, record
body_25:
 fldcw cw_000
 fldl double_a
 fiadds int16
end_25:
 call emit
skip_25:
.if !DOS
 cmpw $26, first_case
 ja skip_26
 cmpw $26, last_case
 jb skip_26
.endif
 fninit
 call clear_payload
 movw $26, record
body_26:
 fldcw cw_000
 fldl double_a
 fimuls int16
end_26:
 call emit
skip_26:
.if !DOS
 cmpw $27, first_case
 ja skip_27
 cmpw $27, last_case
 jb skip_27
.endif
 fninit
 call clear_payload
 movw $27, record
body_27:
 fldcw cw_000
 fldl double_a
 ficoms int16
end_27:
 call emit
skip_27:
.if !DOS
 cmpw $28, first_case
 ja skip_28
 cmpw $28, last_case
 jb skip_28
.endif
 fninit
 call clear_payload
 movw $28, record
body_28:
 fldcw cw_000
 fldl double_a
 ficomps int16
end_28:
 call emit
skip_28:
.if !DOS
 cmpw $29, first_case
 ja skip_29
 cmpw $29, last_case
 jb skip_29
.endif
 fninit
 call clear_payload
 movw $29, record
body_29:
 fldcw cw_000
 fldl double_a
 fisubs int16
end_29:
 call emit
skip_29:
.if !DOS
 cmpw $30, first_case
 ja skip_30
 cmpw $30, last_case
 jb skip_30
.endif
 fninit
 call clear_payload
 movw $30, record
body_30:
 fldcw cw_000
 fldl double_a
 fisubrs int16
end_30:
 call emit
skip_30:
.if !DOS
 cmpw $31, first_case
 ja skip_31
 cmpw $31, last_case
 jb skip_31
.endif
 fninit
 call clear_payload
 movw $31, record
body_31:
 fldcw cw_000
 fldl double_a
 fidivs int16
end_31:
 call emit
skip_31:
.if !DOS
 cmpw $32, first_case
 ja skip_32
 cmpw $32, last_case
 jb skip_32
.endif
 fninit
 call clear_payload
 movw $32, record
body_32:
 fldcw cw_000
 fldl double_a
 fidivrs int16
end_32:
 call emit
skip_32:
.if !DOS
 cmpw $33, first_case
 ja skip_33
 cmpw $33, last_case
 jb skip_33
.endif
 fninit
 call clear_payload
 movw $33, record
body_33:
 fldcw cw_400
 fldl double_a
 fadds single
end_33:
 call emit
skip_33:
.if !DOS
 cmpw $34, first_case
 ja skip_34
 cmpw $34, last_case
 jb skip_34
.endif
 fninit
 call clear_payload
 movw $34, record
body_34:
 fldcw cw_400
 fldl double_a
 fmuls single
end_34:
 call emit
skip_34:
.if !DOS
 cmpw $35, first_case
 ja skip_35
 cmpw $35, last_case
 jb skip_35
.endif
 fninit
 call clear_payload
 movw $35, record
body_35:
 fldcw cw_400
 fldl double_a
 fcoms single
end_35:
 call emit
skip_35:
.if !DOS
 cmpw $36, first_case
 ja skip_36
 cmpw $36, last_case
 jb skip_36
.endif
 fninit
 call clear_payload
 movw $36, record
body_36:
 fldcw cw_400
 fldl double_a
 fcomps single
end_36:
 call emit
skip_36:
.if !DOS
 cmpw $37, first_case
 ja skip_37
 cmpw $37, last_case
 jb skip_37
.endif
 fninit
 call clear_payload
 movw $37, record
body_37:
 fldcw cw_400
 fldl double_a
 fsubs single
end_37:
 call emit
skip_37:
.if !DOS
 cmpw $38, first_case
 ja skip_38
 cmpw $38, last_case
 jb skip_38
.endif
 fninit
 call clear_payload
 movw $38, record
body_38:
 fldcw cw_400
 fldl double_a
 fsubrs single
end_38:
 call emit
skip_38:
.if !DOS
 cmpw $39, first_case
 ja skip_39
 cmpw $39, last_case
 jb skip_39
.endif
 fninit
 call clear_payload
 movw $39, record
body_39:
 fldcw cw_400
 fldl double_a
 fdivs single
end_39:
 call emit
skip_39:
.if !DOS
 cmpw $40, first_case
 ja skip_40
 cmpw $40, last_case
 jb skip_40
.endif
 fninit
 call clear_payload
 movw $40, record
body_40:
 fldcw cw_400
 fldl double_a
 fdivrs single
end_40:
 call emit
skip_40:
.if !DOS
 cmpw $41, first_case
 ja skip_41
 cmpw $41, last_case
 jb skip_41
.endif
 fninit
 call clear_payload
 movw $41, record
body_41:
 fldcw cw_400
 fldl double_a
 faddl double
end_41:
 call emit
skip_41:
.if !DOS
 cmpw $42, first_case
 ja skip_42
 cmpw $42, last_case
 jb skip_42
.endif
 fninit
 call clear_payload
 movw $42, record
body_42:
 fldcw cw_400
 fldl double_a
 fmull double
end_42:
 call emit
skip_42:
.if !DOS
 cmpw $43, first_case
 ja skip_43
 cmpw $43, last_case
 jb skip_43
.endif
 fninit
 call clear_payload
 movw $43, record
body_43:
 fldcw cw_400
 fldl double_a
 fcoml double
end_43:
 call emit
skip_43:
.if !DOS
 cmpw $44, first_case
 ja skip_44
 cmpw $44, last_case
 jb skip_44
.endif
 fninit
 call clear_payload
 movw $44, record
body_44:
 fldcw cw_400
 fldl double_a
 fcompl double
end_44:
 call emit
skip_44:
.if !DOS
 cmpw $45, first_case
 ja skip_45
 cmpw $45, last_case
 jb skip_45
.endif
 fninit
 call clear_payload
 movw $45, record
body_45:
 fldcw cw_400
 fldl double_a
 fsubl double
end_45:
 call emit
skip_45:
.if !DOS
 cmpw $46, first_case
 ja skip_46
 cmpw $46, last_case
 jb skip_46
.endif
 fninit
 call clear_payload
 movw $46, record
body_46:
 fldcw cw_400
 fldl double_a
 fsubrl double
end_46:
 call emit
skip_46:
.if !DOS
 cmpw $47, first_case
 ja skip_47
 cmpw $47, last_case
 jb skip_47
.endif
 fninit
 call clear_payload
 movw $47, record
body_47:
 fldcw cw_400
 fldl double_a
 fdivl double
end_47:
 call emit
skip_47:
.if !DOS
 cmpw $48, first_case
 ja skip_48
 cmpw $48, last_case
 jb skip_48
.endif
 fninit
 call clear_payload
 movw $48, record
body_48:
 fldcw cw_400
 fldl double_a
 fdivrl double
end_48:
 call emit
skip_48:
.if !DOS
 cmpw $49, first_case
 ja skip_49
 cmpw $49, last_case
 jb skip_49
.endif
 fninit
 call clear_payload
 movw $49, record
body_49:
 fldcw cw_400
 fldl double_a
 fiaddl int32
end_49:
 call emit
skip_49:
.if !DOS
 cmpw $50, first_case
 ja skip_50
 cmpw $50, last_case
 jb skip_50
.endif
 fninit
 call clear_payload
 movw $50, record
body_50:
 fldcw cw_400
 fldl double_a
 fimull int32
end_50:
 call emit
skip_50:
.if !DOS
 cmpw $51, first_case
 ja skip_51
 cmpw $51, last_case
 jb skip_51
.endif
 fninit
 call clear_payload
 movw $51, record
body_51:
 fldcw cw_400
 fldl double_a
 ficoml int32
end_51:
 call emit
skip_51:
.if !DOS
 cmpw $52, first_case
 ja skip_52
 cmpw $52, last_case
 jb skip_52
.endif
 fninit
 call clear_payload
 movw $52, record
body_52:
 fldcw cw_400
 fldl double_a
 ficompl int32
end_52:
 call emit
skip_52:
.if !DOS
 cmpw $53, first_case
 ja skip_53
 cmpw $53, last_case
 jb skip_53
.endif
 fninit
 call clear_payload
 movw $53, record
body_53:
 fldcw cw_400
 fldl double_a
 fisubl int32
end_53:
 call emit
skip_53:
.if !DOS
 cmpw $54, first_case
 ja skip_54
 cmpw $54, last_case
 jb skip_54
.endif
 fninit
 call clear_payload
 movw $54, record
body_54:
 fldcw cw_400
 fldl double_a
 fisubrl int32
end_54:
 call emit
skip_54:
.if !DOS
 cmpw $55, first_case
 ja skip_55
 cmpw $55, last_case
 jb skip_55
.endif
 fninit
 call clear_payload
 movw $55, record
body_55:
 fldcw cw_400
 fldl double_a
 fidivl int32
end_55:
 call emit
skip_55:
.if !DOS
 cmpw $56, first_case
 ja skip_56
 cmpw $56, last_case
 jb skip_56
.endif
 fninit
 call clear_payload
 movw $56, record
body_56:
 fldcw cw_400
 fldl double_a
 fidivrl int32
end_56:
 call emit
skip_56:
.if !DOS
 cmpw $57, first_case
 ja skip_57
 cmpw $57, last_case
 jb skip_57
.endif
 fninit
 call clear_payload
 movw $57, record
body_57:
 fldcw cw_400
 fldl double_a
 fiadds int16
end_57:
 call emit
skip_57:
.if !DOS
 cmpw $58, first_case
 ja skip_58
 cmpw $58, last_case
 jb skip_58
.endif
 fninit
 call clear_payload
 movw $58, record
body_58:
 fldcw cw_400
 fldl double_a
 fimuls int16
end_58:
 call emit
skip_58:
.if !DOS
 cmpw $59, first_case
 ja skip_59
 cmpw $59, last_case
 jb skip_59
.endif
 fninit
 call clear_payload
 movw $59, record
body_59:
 fldcw cw_400
 fldl double_a
 ficoms int16
end_59:
 call emit
skip_59:
.if !DOS
 cmpw $60, first_case
 ja skip_60
 cmpw $60, last_case
 jb skip_60
.endif
 fninit
 call clear_payload
 movw $60, record
body_60:
 fldcw cw_400
 fldl double_a
 ficomps int16
end_60:
 call emit
skip_60:
.if !DOS
 cmpw $61, first_case
 ja skip_61
 cmpw $61, last_case
 jb skip_61
.endif
 fninit
 call clear_payload
 movw $61, record
body_61:
 fldcw cw_400
 fldl double_a
 fisubs int16
end_61:
 call emit
skip_61:
.if !DOS
 cmpw $62, first_case
 ja skip_62
 cmpw $62, last_case
 jb skip_62
.endif
 fninit
 call clear_payload
 movw $62, record
body_62:
 fldcw cw_400
 fldl double_a
 fisubrs int16
end_62:
 call emit
skip_62:
.if !DOS
 cmpw $63, first_case
 ja skip_63
 cmpw $63, last_case
 jb skip_63
.endif
 fninit
 call clear_payload
 movw $63, record
body_63:
 fldcw cw_400
 fldl double_a
 fidivs int16
end_63:
 call emit
skip_63:
.if !DOS
 cmpw $64, first_case
 ja skip_64
 cmpw $64, last_case
 jb skip_64
.endif
 fninit
 call clear_payload
 movw $64, record
body_64:
 fldcw cw_400
 fldl double_a
 fidivrs int16
end_64:
 call emit
skip_64:
.if !DOS
 cmpw $65, first_case
 ja skip_65
 cmpw $65, last_case
 jb skip_65
.endif
 fninit
 call clear_payload
 movw $65, record
body_65:
 fldcw cw_800
 fldl double_a
 fadds single
end_65:
 call emit
skip_65:
.if !DOS
 cmpw $66, first_case
 ja skip_66
 cmpw $66, last_case
 jb skip_66
.endif
 fninit
 call clear_payload
 movw $66, record
body_66:
 fldcw cw_800
 fldl double_a
 fmuls single
end_66:
 call emit
skip_66:
.if !DOS
 cmpw $67, first_case
 ja skip_67
 cmpw $67, last_case
 jb skip_67
.endif
 fninit
 call clear_payload
 movw $67, record
body_67:
 fldcw cw_800
 fldl double_a
 fcoms single
end_67:
 call emit
skip_67:
.if !DOS
 cmpw $68, first_case
 ja skip_68
 cmpw $68, last_case
 jb skip_68
.endif
 fninit
 call clear_payload
 movw $68, record
body_68:
 fldcw cw_800
 fldl double_a
 fcomps single
end_68:
 call emit
skip_68:
.if !DOS
 cmpw $69, first_case
 ja skip_69
 cmpw $69, last_case
 jb skip_69
.endif
 fninit
 call clear_payload
 movw $69, record
body_69:
 fldcw cw_800
 fldl double_a
 fsubs single
end_69:
 call emit
skip_69:
.if !DOS
 cmpw $70, first_case
 ja skip_70
 cmpw $70, last_case
 jb skip_70
.endif
 fninit
 call clear_payload
 movw $70, record
body_70:
 fldcw cw_800
 fldl double_a
 fsubrs single
end_70:
 call emit
skip_70:
.if !DOS
 cmpw $71, first_case
 ja skip_71
 cmpw $71, last_case
 jb skip_71
.endif
 fninit
 call clear_payload
 movw $71, record
body_71:
 fldcw cw_800
 fldl double_a
 fdivs single
end_71:
 call emit
skip_71:
.if !DOS
 cmpw $72, first_case
 ja skip_72
 cmpw $72, last_case
 jb skip_72
.endif
 fninit
 call clear_payload
 movw $72, record
body_72:
 fldcw cw_800
 fldl double_a
 fdivrs single
end_72:
 call emit
skip_72:
.if !DOS
 cmpw $73, first_case
 ja skip_73
 cmpw $73, last_case
 jb skip_73
.endif
 fninit
 call clear_payload
 movw $73, record
body_73:
 fldcw cw_800
 fldl double_a
 faddl double
end_73:
 call emit
skip_73:
.if !DOS
 cmpw $74, first_case
 ja skip_74
 cmpw $74, last_case
 jb skip_74
.endif
 fninit
 call clear_payload
 movw $74, record
body_74:
 fldcw cw_800
 fldl double_a
 fmull double
end_74:
 call emit
skip_74:
.if !DOS
 cmpw $75, first_case
 ja skip_75
 cmpw $75, last_case
 jb skip_75
.endif
 fninit
 call clear_payload
 movw $75, record
body_75:
 fldcw cw_800
 fldl double_a
 fcoml double
end_75:
 call emit
skip_75:
.if !DOS
 cmpw $76, first_case
 ja skip_76
 cmpw $76, last_case
 jb skip_76
.endif
 fninit
 call clear_payload
 movw $76, record
body_76:
 fldcw cw_800
 fldl double_a
 fcompl double
end_76:
 call emit
skip_76:
.if !DOS
 cmpw $77, first_case
 ja skip_77
 cmpw $77, last_case
 jb skip_77
.endif
 fninit
 call clear_payload
 movw $77, record
body_77:
 fldcw cw_800
 fldl double_a
 fsubl double
end_77:
 call emit
skip_77:
.if !DOS
 cmpw $78, first_case
 ja skip_78
 cmpw $78, last_case
 jb skip_78
.endif
 fninit
 call clear_payload
 movw $78, record
body_78:
 fldcw cw_800
 fldl double_a
 fsubrl double
end_78:
 call emit
skip_78:
.if !DOS
 cmpw $79, first_case
 ja skip_79
 cmpw $79, last_case
 jb skip_79
.endif
 fninit
 call clear_payload
 movw $79, record
body_79:
 fldcw cw_800
 fldl double_a
 fdivl double
end_79:
 call emit
skip_79:
.if !DOS
 cmpw $80, first_case
 ja skip_80
 cmpw $80, last_case
 jb skip_80
.endif
 fninit
 call clear_payload
 movw $80, record
body_80:
 fldcw cw_800
 fldl double_a
 fdivrl double
end_80:
 call emit
skip_80:
.if !DOS
 cmpw $81, first_case
 ja skip_81
 cmpw $81, last_case
 jb skip_81
.endif
 fninit
 call clear_payload
 movw $81, record
body_81:
 fldcw cw_800
 fldl double_a
 fiaddl int32
end_81:
 call emit
skip_81:
.if !DOS
 cmpw $82, first_case
 ja skip_82
 cmpw $82, last_case
 jb skip_82
.endif
 fninit
 call clear_payload
 movw $82, record
body_82:
 fldcw cw_800
 fldl double_a
 fimull int32
end_82:
 call emit
skip_82:
.if !DOS
 cmpw $83, first_case
 ja skip_83
 cmpw $83, last_case
 jb skip_83
.endif
 fninit
 call clear_payload
 movw $83, record
body_83:
 fldcw cw_800
 fldl double_a
 ficoml int32
end_83:
 call emit
skip_83:
.if !DOS
 cmpw $84, first_case
 ja skip_84
 cmpw $84, last_case
 jb skip_84
.endif
 fninit
 call clear_payload
 movw $84, record
body_84:
 fldcw cw_800
 fldl double_a
 ficompl int32
end_84:
 call emit
skip_84:
.if !DOS
 cmpw $85, first_case
 ja skip_85
 cmpw $85, last_case
 jb skip_85
.endif
 fninit
 call clear_payload
 movw $85, record
body_85:
 fldcw cw_800
 fldl double_a
 fisubl int32
end_85:
 call emit
skip_85:
.if !DOS
 cmpw $86, first_case
 ja skip_86
 cmpw $86, last_case
 jb skip_86
.endif
 fninit
 call clear_payload
 movw $86, record
body_86:
 fldcw cw_800
 fldl double_a
 fisubrl int32
end_86:
 call emit
skip_86:
.if !DOS
 cmpw $87, first_case
 ja skip_87
 cmpw $87, last_case
 jb skip_87
.endif
 fninit
 call clear_payload
 movw $87, record
body_87:
 fldcw cw_800
 fldl double_a
 fidivl int32
end_87:
 call emit
skip_87:
.if !DOS
 cmpw $88, first_case
 ja skip_88
 cmpw $88, last_case
 jb skip_88
.endif
 fninit
 call clear_payload
 movw $88, record
body_88:
 fldcw cw_800
 fldl double_a
 fidivrl int32
end_88:
 call emit
skip_88:
.if !DOS
 cmpw $89, first_case
 ja skip_89
 cmpw $89, last_case
 jb skip_89
.endif
 fninit
 call clear_payload
 movw $89, record
body_89:
 fldcw cw_800
 fldl double_a
 fiadds int16
end_89:
 call emit
skip_89:
.if !DOS
 cmpw $90, first_case
 ja skip_90
 cmpw $90, last_case
 jb skip_90
.endif
 fninit
 call clear_payload
 movw $90, record
body_90:
 fldcw cw_800
 fldl double_a
 fimuls int16
end_90:
 call emit
skip_90:
.if !DOS
 cmpw $91, first_case
 ja skip_91
 cmpw $91, last_case
 jb skip_91
.endif
 fninit
 call clear_payload
 movw $91, record
body_91:
 fldcw cw_800
 fldl double_a
 ficoms int16
end_91:
 call emit
skip_91:
.if !DOS
 cmpw $92, first_case
 ja skip_92
 cmpw $92, last_case
 jb skip_92
.endif
 fninit
 call clear_payload
 movw $92, record
body_92:
 fldcw cw_800
 fldl double_a
 ficomps int16
end_92:
 call emit
skip_92:
.if !DOS
 cmpw $93, first_case
 ja skip_93
 cmpw $93, last_case
 jb skip_93
.endif
 fninit
 call clear_payload
 movw $93, record
body_93:
 fldcw cw_800
 fldl double_a
 fisubs int16
end_93:
 call emit
skip_93:
.if !DOS
 cmpw $94, first_case
 ja skip_94
 cmpw $94, last_case
 jb skip_94
.endif
 fninit
 call clear_payload
 movw $94, record
body_94:
 fldcw cw_800
 fldl double_a
 fisubrs int16
end_94:
 call emit
skip_94:
.if !DOS
 cmpw $95, first_case
 ja skip_95
 cmpw $95, last_case
 jb skip_95
.endif
 fninit
 call clear_payload
 movw $95, record
body_95:
 fldcw cw_800
 fldl double_a
 fidivs int16
end_95:
 call emit
skip_95:
.if !DOS
 cmpw $96, first_case
 ja skip_96
 cmpw $96, last_case
 jb skip_96
.endif
 fninit
 call clear_payload
 movw $96, record
body_96:
 fldcw cw_800
 fldl double_a
 fidivrs int16
end_96:
 call emit
skip_96:
.if !DOS
 cmpw $97, first_case
 ja skip_97
 cmpw $97, last_case
 jb skip_97
.endif
 fninit
 call clear_payload
 movw $97, record
body_97:
 fldcw cw_c00
 fldl double_a
 fadds single
end_97:
 call emit
skip_97:
.if !DOS
 cmpw $98, first_case
 ja skip_98
 cmpw $98, last_case
 jb skip_98
.endif
 fninit
 call clear_payload
 movw $98, record
body_98:
 fldcw cw_c00
 fldl double_a
 fmuls single
end_98:
 call emit
skip_98:
.if !DOS
 cmpw $99, first_case
 ja skip_99
 cmpw $99, last_case
 jb skip_99
.endif
 fninit
 call clear_payload
 movw $99, record
body_99:
 fldcw cw_c00
 fldl double_a
 fcoms single
end_99:
 call emit
skip_99:
.if !DOS
 cmpw $100, first_case
 ja skip_100
 cmpw $100, last_case
 jb skip_100
.endif
 fninit
 call clear_payload
 movw $100, record
body_100:
 fldcw cw_c00
 fldl double_a
 fcomps single
end_100:
 call emit
skip_100:
.if !DOS
 cmpw $101, first_case
 ja skip_101
 cmpw $101, last_case
 jb skip_101
.endif
 fninit
 call clear_payload
 movw $101, record
body_101:
 fldcw cw_c00
 fldl double_a
 fsubs single
end_101:
 call emit
skip_101:
.if !DOS
 cmpw $102, first_case
 ja skip_102
 cmpw $102, last_case
 jb skip_102
.endif
 fninit
 call clear_payload
 movw $102, record
body_102:
 fldcw cw_c00
 fldl double_a
 fsubrs single
end_102:
 call emit
skip_102:
.if !DOS
 cmpw $103, first_case
 ja skip_103
 cmpw $103, last_case
 jb skip_103
.endif
 fninit
 call clear_payload
 movw $103, record
body_103:
 fldcw cw_c00
 fldl double_a
 fdivs single
end_103:
 call emit
skip_103:
.if !DOS
 cmpw $104, first_case
 ja skip_104
 cmpw $104, last_case
 jb skip_104
.endif
 fninit
 call clear_payload
 movw $104, record
body_104:
 fldcw cw_c00
 fldl double_a
 fdivrs single
end_104:
 call emit
skip_104:
.if !DOS
 cmpw $105, first_case
 ja skip_105
 cmpw $105, last_case
 jb skip_105
.endif
 fninit
 call clear_payload
 movw $105, record
body_105:
 fldcw cw_c00
 fldl double_a
 faddl double
end_105:
 call emit
skip_105:
.if !DOS
 cmpw $106, first_case
 ja skip_106
 cmpw $106, last_case
 jb skip_106
.endif
 fninit
 call clear_payload
 movw $106, record
body_106:
 fldcw cw_c00
 fldl double_a
 fmull double
end_106:
 call emit
skip_106:
.if !DOS
 cmpw $107, first_case
 ja skip_107
 cmpw $107, last_case
 jb skip_107
.endif
 fninit
 call clear_payload
 movw $107, record
body_107:
 fldcw cw_c00
 fldl double_a
 fcoml double
end_107:
 call emit
skip_107:
.if !DOS
 cmpw $108, first_case
 ja skip_108
 cmpw $108, last_case
 jb skip_108
.endif
 fninit
 call clear_payload
 movw $108, record
body_108:
 fldcw cw_c00
 fldl double_a
 fcompl double
end_108:
 call emit
skip_108:
.if !DOS
 cmpw $109, first_case
 ja skip_109
 cmpw $109, last_case
 jb skip_109
.endif
 fninit
 call clear_payload
 movw $109, record
body_109:
 fldcw cw_c00
 fldl double_a
 fsubl double
end_109:
 call emit
skip_109:
.if !DOS
 cmpw $110, first_case
 ja skip_110
 cmpw $110, last_case
 jb skip_110
.endif
 fninit
 call clear_payload
 movw $110, record
body_110:
 fldcw cw_c00
 fldl double_a
 fsubrl double
end_110:
 call emit
skip_110:
.if !DOS
 cmpw $111, first_case
 ja skip_111
 cmpw $111, last_case
 jb skip_111
.endif
 fninit
 call clear_payload
 movw $111, record
body_111:
 fldcw cw_c00
 fldl double_a
 fdivl double
end_111:
 call emit
skip_111:
.if !DOS
 cmpw $112, first_case
 ja skip_112
 cmpw $112, last_case
 jb skip_112
.endif
 fninit
 call clear_payload
 movw $112, record
body_112:
 fldcw cw_c00
 fldl double_a
 fdivrl double
end_112:
 call emit
skip_112:
.if !DOS
 cmpw $113, first_case
 ja skip_113
 cmpw $113, last_case
 jb skip_113
.endif
 fninit
 call clear_payload
 movw $113, record
body_113:
 fldcw cw_c00
 fldl double_a
 fiaddl int32
end_113:
 call emit
skip_113:
.if !DOS
 cmpw $114, first_case
 ja skip_114
 cmpw $114, last_case
 jb skip_114
.endif
 fninit
 call clear_payload
 movw $114, record
body_114:
 fldcw cw_c00
 fldl double_a
 fimull int32
end_114:
 call emit
skip_114:
.if !DOS
 cmpw $115, first_case
 ja skip_115
 cmpw $115, last_case
 jb skip_115
.endif
 fninit
 call clear_payload
 movw $115, record
body_115:
 fldcw cw_c00
 fldl double_a
 ficoml int32
end_115:
 call emit
skip_115:
.if !DOS
 cmpw $116, first_case
 ja skip_116
 cmpw $116, last_case
 jb skip_116
.endif
 fninit
 call clear_payload
 movw $116, record
body_116:
 fldcw cw_c00
 fldl double_a
 ficompl int32
end_116:
 call emit
skip_116:
.if !DOS
 cmpw $117, first_case
 ja skip_117
 cmpw $117, last_case
 jb skip_117
.endif
 fninit
 call clear_payload
 movw $117, record
body_117:
 fldcw cw_c00
 fldl double_a
 fisubl int32
end_117:
 call emit
skip_117:
.if !DOS
 cmpw $118, first_case
 ja skip_118
 cmpw $118, last_case
 jb skip_118
.endif
 fninit
 call clear_payload
 movw $118, record
body_118:
 fldcw cw_c00
 fldl double_a
 fisubrl int32
end_118:
 call emit
skip_118:
.if !DOS
 cmpw $119, first_case
 ja skip_119
 cmpw $119, last_case
 jb skip_119
.endif
 fninit
 call clear_payload
 movw $119, record
body_119:
 fldcw cw_c00
 fldl double_a
 fidivl int32
end_119:
 call emit
skip_119:
.if !DOS
 cmpw $120, first_case
 ja skip_120
 cmpw $120, last_case
 jb skip_120
.endif
 fninit
 call clear_payload
 movw $120, record
body_120:
 fldcw cw_c00
 fldl double_a
 fidivrl int32
end_120:
 call emit
skip_120:
.if !DOS
 cmpw $121, first_case
 ja skip_121
 cmpw $121, last_case
 jb skip_121
.endif
 fninit
 call clear_payload
 movw $121, record
body_121:
 fldcw cw_c00
 fldl double_a
 fiadds int16
end_121:
 call emit
skip_121:
.if !DOS
 cmpw $122, first_case
 ja skip_122
 cmpw $122, last_case
 jb skip_122
.endif
 fninit
 call clear_payload
 movw $122, record
body_122:
 fldcw cw_c00
 fldl double_a
 fimuls int16
end_122:
 call emit
skip_122:
.if !DOS
 cmpw $123, first_case
 ja skip_123
 cmpw $123, last_case
 jb skip_123
.endif
 fninit
 call clear_payload
 movw $123, record
body_123:
 fldcw cw_c00
 fldl double_a
 ficoms int16
end_123:
 call emit
skip_123:
.if !DOS
 cmpw $124, first_case
 ja skip_124
 cmpw $124, last_case
 jb skip_124
.endif
 fninit
 call clear_payload
 movw $124, record
body_124:
 fldcw cw_c00
 fldl double_a
 ficomps int16
end_124:
 call emit
skip_124:
.if !DOS
 cmpw $125, first_case
 ja skip_125
 cmpw $125, last_case
 jb skip_125
.endif
 fninit
 call clear_payload
 movw $125, record
body_125:
 fldcw cw_c00
 fldl double_a
 fisubs int16
end_125:
 call emit
skip_125:
.if !DOS
 cmpw $126, first_case
 ja skip_126
 cmpw $126, last_case
 jb skip_126
.endif
 fninit
 call clear_payload
 movw $126, record
body_126:
 fldcw cw_c00
 fldl double_a
 fisubrs int16
end_126:
 call emit
skip_126:
.if !DOS
 cmpw $127, first_case
 ja skip_127
 cmpw $127, last_case
 jb skip_127
.endif
 fninit
 call clear_payload
 movw $127, record
body_127:
 fldcw cw_c00
 fldl double_a
 fidivs int16
end_127:
 call emit
skip_127:
.if !DOS
 cmpw $128, first_case
 ja skip_128
 cmpw $128, last_case
 jb skip_128
.endif
 fninit
 call clear_payload
 movw $128, record
body_128:
 fldcw cw_c00
 fldl double_a
 fidivrs int16
end_128:
 call emit
skip_128:
.if !DOS
 cmpw $129, first_case
 ja skip_129
 cmpw $129, last_case
 jb skip_129
.endif
 fninit
 call clear_payload
 movw $129, record
body_129:
 fldcw cw_200
 fldl double_a
 fadds single
end_129:
 call emit
skip_129:
.if !DOS
 cmpw $130, first_case
 ja skip_130
 cmpw $130, last_case
 jb skip_130
.endif
 fninit
 call clear_payload
 movw $130, record
body_130:
 fldcw cw_200
 fldl double_a
 fmuls single
end_130:
 call emit
skip_130:
.if !DOS
 cmpw $131, first_case
 ja skip_131
 cmpw $131, last_case
 jb skip_131
.endif
 fninit
 call clear_payload
 movw $131, record
body_131:
 fldcw cw_200
 fldl double_a
 fcoms single
end_131:
 call emit
skip_131:
.if !DOS
 cmpw $132, first_case
 ja skip_132
 cmpw $132, last_case
 jb skip_132
.endif
 fninit
 call clear_payload
 movw $132, record
body_132:
 fldcw cw_200
 fldl double_a
 fcomps single
end_132:
 call emit
skip_132:
.if !DOS
 cmpw $133, first_case
 ja skip_133
 cmpw $133, last_case
 jb skip_133
.endif
 fninit
 call clear_payload
 movw $133, record
body_133:
 fldcw cw_200
 fldl double_a
 fsubs single
end_133:
 call emit
skip_133:
.if !DOS
 cmpw $134, first_case
 ja skip_134
 cmpw $134, last_case
 jb skip_134
.endif
 fninit
 call clear_payload
 movw $134, record
body_134:
 fldcw cw_200
 fldl double_a
 fsubrs single
end_134:
 call emit
skip_134:
.if !DOS
 cmpw $135, first_case
 ja skip_135
 cmpw $135, last_case
 jb skip_135
.endif
 fninit
 call clear_payload
 movw $135, record
body_135:
 fldcw cw_200
 fldl double_a
 fdivs single
end_135:
 call emit
skip_135:
.if !DOS
 cmpw $136, first_case
 ja skip_136
 cmpw $136, last_case
 jb skip_136
.endif
 fninit
 call clear_payload
 movw $136, record
body_136:
 fldcw cw_200
 fldl double_a
 fdivrs single
end_136:
 call emit
skip_136:
.if !DOS
 cmpw $137, first_case
 ja skip_137
 cmpw $137, last_case
 jb skip_137
.endif
 fninit
 call clear_payload
 movw $137, record
body_137:
 fldcw cw_200
 fldl double_a
 faddl double
end_137:
 call emit
skip_137:
.if !DOS
 cmpw $138, first_case
 ja skip_138
 cmpw $138, last_case
 jb skip_138
.endif
 fninit
 call clear_payload
 movw $138, record
body_138:
 fldcw cw_200
 fldl double_a
 fmull double
end_138:
 call emit
skip_138:
.if !DOS
 cmpw $139, first_case
 ja skip_139
 cmpw $139, last_case
 jb skip_139
.endif
 fninit
 call clear_payload
 movw $139, record
body_139:
 fldcw cw_200
 fldl double_a
 fcoml double
end_139:
 call emit
skip_139:
.if !DOS
 cmpw $140, first_case
 ja skip_140
 cmpw $140, last_case
 jb skip_140
.endif
 fninit
 call clear_payload
 movw $140, record
body_140:
 fldcw cw_200
 fldl double_a
 fcompl double
end_140:
 call emit
skip_140:
.if !DOS
 cmpw $141, first_case
 ja skip_141
 cmpw $141, last_case
 jb skip_141
.endif
 fninit
 call clear_payload
 movw $141, record
body_141:
 fldcw cw_200
 fldl double_a
 fsubl double
end_141:
 call emit
skip_141:
.if !DOS
 cmpw $142, first_case
 ja skip_142
 cmpw $142, last_case
 jb skip_142
.endif
 fninit
 call clear_payload
 movw $142, record
body_142:
 fldcw cw_200
 fldl double_a
 fsubrl double
end_142:
 call emit
skip_142:
.if !DOS
 cmpw $143, first_case
 ja skip_143
 cmpw $143, last_case
 jb skip_143
.endif
 fninit
 call clear_payload
 movw $143, record
body_143:
 fldcw cw_200
 fldl double_a
 fdivl double
end_143:
 call emit
skip_143:
.if !DOS
 cmpw $144, first_case
 ja skip_144
 cmpw $144, last_case
 jb skip_144
.endif
 fninit
 call clear_payload
 movw $144, record
body_144:
 fldcw cw_200
 fldl double_a
 fdivrl double
end_144:
 call emit
skip_144:
.if !DOS
 cmpw $145, first_case
 ja skip_145
 cmpw $145, last_case
 jb skip_145
.endif
 fninit
 call clear_payload
 movw $145, record
body_145:
 fldcw cw_200
 fldl double_a
 fiaddl int32
end_145:
 call emit
skip_145:
.if !DOS
 cmpw $146, first_case
 ja skip_146
 cmpw $146, last_case
 jb skip_146
.endif
 fninit
 call clear_payload
 movw $146, record
body_146:
 fldcw cw_200
 fldl double_a
 fimull int32
end_146:
 call emit
skip_146:
.if !DOS
 cmpw $147, first_case
 ja skip_147
 cmpw $147, last_case
 jb skip_147
.endif
 fninit
 call clear_payload
 movw $147, record
body_147:
 fldcw cw_200
 fldl double_a
 ficoml int32
end_147:
 call emit
skip_147:
.if !DOS
 cmpw $148, first_case
 ja skip_148
 cmpw $148, last_case
 jb skip_148
.endif
 fninit
 call clear_payload
 movw $148, record
body_148:
 fldcw cw_200
 fldl double_a
 ficompl int32
end_148:
 call emit
skip_148:
.if !DOS
 cmpw $149, first_case
 ja skip_149
 cmpw $149, last_case
 jb skip_149
.endif
 fninit
 call clear_payload
 movw $149, record
body_149:
 fldcw cw_200
 fldl double_a
 fisubl int32
end_149:
 call emit
skip_149:
.if !DOS
 cmpw $150, first_case
 ja skip_150
 cmpw $150, last_case
 jb skip_150
.endif
 fninit
 call clear_payload
 movw $150, record
body_150:
 fldcw cw_200
 fldl double_a
 fisubrl int32
end_150:
 call emit
skip_150:
.if !DOS
 cmpw $151, first_case
 ja skip_151
 cmpw $151, last_case
 jb skip_151
.endif
 fninit
 call clear_payload
 movw $151, record
body_151:
 fldcw cw_200
 fldl double_a
 fidivl int32
end_151:
 call emit
skip_151:
.if !DOS
 cmpw $152, first_case
 ja skip_152
 cmpw $152, last_case
 jb skip_152
.endif
 fninit
 call clear_payload
 movw $152, record
body_152:
 fldcw cw_200
 fldl double_a
 fidivrl int32
end_152:
 call emit
skip_152:
.if !DOS
 cmpw $153, first_case
 ja skip_153
 cmpw $153, last_case
 jb skip_153
.endif
 fninit
 call clear_payload
 movw $153, record
body_153:
 fldcw cw_200
 fldl double_a
 fiadds int16
end_153:
 call emit
skip_153:
.if !DOS
 cmpw $154, first_case
 ja skip_154
 cmpw $154, last_case
 jb skip_154
.endif
 fninit
 call clear_payload
 movw $154, record
body_154:
 fldcw cw_200
 fldl double_a
 fimuls int16
end_154:
 call emit
skip_154:
.if !DOS
 cmpw $155, first_case
 ja skip_155
 cmpw $155, last_case
 jb skip_155
.endif
 fninit
 call clear_payload
 movw $155, record
body_155:
 fldcw cw_200
 fldl double_a
 ficoms int16
end_155:
 call emit
skip_155:
.if !DOS
 cmpw $156, first_case
 ja skip_156
 cmpw $156, last_case
 jb skip_156
.endif
 fninit
 call clear_payload
 movw $156, record
body_156:
 fldcw cw_200
 fldl double_a
 ficomps int16
end_156:
 call emit
skip_156:
.if !DOS
 cmpw $157, first_case
 ja skip_157
 cmpw $157, last_case
 jb skip_157
.endif
 fninit
 call clear_payload
 movw $157, record
body_157:
 fldcw cw_200
 fldl double_a
 fisubs int16
end_157:
 call emit
skip_157:
.if !DOS
 cmpw $158, first_case
 ja skip_158
 cmpw $158, last_case
 jb skip_158
.endif
 fninit
 call clear_payload
 movw $158, record
body_158:
 fldcw cw_200
 fldl double_a
 fisubrs int16
end_158:
 call emit
skip_158:
.if !DOS
 cmpw $159, first_case
 ja skip_159
 cmpw $159, last_case
 jb skip_159
.endif
 fninit
 call clear_payload
 movw $159, record
body_159:
 fldcw cw_200
 fldl double_a
 fidivs int16
end_159:
 call emit
skip_159:
.if !DOS
 cmpw $160, first_case
 ja skip_160
 cmpw $160, last_case
 jb skip_160
.endif
 fninit
 call clear_payload
 movw $160, record
body_160:
 fldcw cw_200
 fldl double_a
 fidivrs int16
end_160:
 call emit
skip_160:
.if !DOS
 cmpw $161, first_case
 ja skip_161
 cmpw $161, last_case
 jb skip_161
.endif
 fninit
 call clear_payload
 movw $161, record
body_161:
 fldcw cw_600
 fldl double_a
 fadds single
end_161:
 call emit
skip_161:
.if !DOS
 cmpw $162, first_case
 ja skip_162
 cmpw $162, last_case
 jb skip_162
.endif
 fninit
 call clear_payload
 movw $162, record
body_162:
 fldcw cw_600
 fldl double_a
 fmuls single
end_162:
 call emit
skip_162:
.if !DOS
 cmpw $163, first_case
 ja skip_163
 cmpw $163, last_case
 jb skip_163
.endif
 fninit
 call clear_payload
 movw $163, record
body_163:
 fldcw cw_600
 fldl double_a
 fcoms single
end_163:
 call emit
skip_163:
.if !DOS
 cmpw $164, first_case
 ja skip_164
 cmpw $164, last_case
 jb skip_164
.endif
 fninit
 call clear_payload
 movw $164, record
body_164:
 fldcw cw_600
 fldl double_a
 fcomps single
end_164:
 call emit
skip_164:
.if !DOS
 cmpw $165, first_case
 ja skip_165
 cmpw $165, last_case
 jb skip_165
.endif
 fninit
 call clear_payload
 movw $165, record
body_165:
 fldcw cw_600
 fldl double_a
 fsubs single
end_165:
 call emit
skip_165:
.if !DOS
 cmpw $166, first_case
 ja skip_166
 cmpw $166, last_case
 jb skip_166
.endif
 fninit
 call clear_payload
 movw $166, record
body_166:
 fldcw cw_600
 fldl double_a
 fsubrs single
end_166:
 call emit
skip_166:
.if !DOS
 cmpw $167, first_case
 ja skip_167
 cmpw $167, last_case
 jb skip_167
.endif
 fninit
 call clear_payload
 movw $167, record
body_167:
 fldcw cw_600
 fldl double_a
 fdivs single
end_167:
 call emit
skip_167:
.if !DOS
 cmpw $168, first_case
 ja skip_168
 cmpw $168, last_case
 jb skip_168
.endif
 fninit
 call clear_payload
 movw $168, record
body_168:
 fldcw cw_600
 fldl double_a
 fdivrs single
end_168:
 call emit
skip_168:
.if !DOS
 cmpw $169, first_case
 ja skip_169
 cmpw $169, last_case
 jb skip_169
.endif
 fninit
 call clear_payload
 movw $169, record
body_169:
 fldcw cw_600
 fldl double_a
 faddl double
end_169:
 call emit
skip_169:
.if !DOS
 cmpw $170, first_case
 ja skip_170
 cmpw $170, last_case
 jb skip_170
.endif
 fninit
 call clear_payload
 movw $170, record
body_170:
 fldcw cw_600
 fldl double_a
 fmull double
end_170:
 call emit
skip_170:
.if !DOS
 cmpw $171, first_case
 ja skip_171
 cmpw $171, last_case
 jb skip_171
.endif
 fninit
 call clear_payload
 movw $171, record
body_171:
 fldcw cw_600
 fldl double_a
 fcoml double
end_171:
 call emit
skip_171:
.if !DOS
 cmpw $172, first_case
 ja skip_172
 cmpw $172, last_case
 jb skip_172
.endif
 fninit
 call clear_payload
 movw $172, record
body_172:
 fldcw cw_600
 fldl double_a
 fcompl double
end_172:
 call emit
skip_172:
.if !DOS
 cmpw $173, first_case
 ja skip_173
 cmpw $173, last_case
 jb skip_173
.endif
 fninit
 call clear_payload
 movw $173, record
body_173:
 fldcw cw_600
 fldl double_a
 fsubl double
end_173:
 call emit
skip_173:
.if !DOS
 cmpw $174, first_case
 ja skip_174
 cmpw $174, last_case
 jb skip_174
.endif
 fninit
 call clear_payload
 movw $174, record
body_174:
 fldcw cw_600
 fldl double_a
 fsubrl double
end_174:
 call emit
skip_174:
.if !DOS
 cmpw $175, first_case
 ja skip_175
 cmpw $175, last_case
 jb skip_175
.endif
 fninit
 call clear_payload
 movw $175, record
body_175:
 fldcw cw_600
 fldl double_a
 fdivl double
end_175:
 call emit
skip_175:
.if !DOS
 cmpw $176, first_case
 ja skip_176
 cmpw $176, last_case
 jb skip_176
.endif
 fninit
 call clear_payload
 movw $176, record
body_176:
 fldcw cw_600
 fldl double_a
 fdivrl double
end_176:
 call emit
skip_176:
.if !DOS
 cmpw $177, first_case
 ja skip_177
 cmpw $177, last_case
 jb skip_177
.endif
 fninit
 call clear_payload
 movw $177, record
body_177:
 fldcw cw_600
 fldl double_a
 fiaddl int32
end_177:
 call emit
skip_177:
.if !DOS
 cmpw $178, first_case
 ja skip_178
 cmpw $178, last_case
 jb skip_178
.endif
 fninit
 call clear_payload
 movw $178, record
body_178:
 fldcw cw_600
 fldl double_a
 fimull int32
end_178:
 call emit
skip_178:
.if !DOS
 cmpw $179, first_case
 ja skip_179
 cmpw $179, last_case
 jb skip_179
.endif
 fninit
 call clear_payload
 movw $179, record
body_179:
 fldcw cw_600
 fldl double_a
 ficoml int32
end_179:
 call emit
skip_179:
.if !DOS
 cmpw $180, first_case
 ja skip_180
 cmpw $180, last_case
 jb skip_180
.endif
 fninit
 call clear_payload
 movw $180, record
body_180:
 fldcw cw_600
 fldl double_a
 ficompl int32
end_180:
 call emit
skip_180:
.if !DOS
 cmpw $181, first_case
 ja skip_181
 cmpw $181, last_case
 jb skip_181
.endif
 fninit
 call clear_payload
 movw $181, record
body_181:
 fldcw cw_600
 fldl double_a
 fisubl int32
end_181:
 call emit
skip_181:
.if !DOS
 cmpw $182, first_case
 ja skip_182
 cmpw $182, last_case
 jb skip_182
.endif
 fninit
 call clear_payload
 movw $182, record
body_182:
 fldcw cw_600
 fldl double_a
 fisubrl int32
end_182:
 call emit
skip_182:
.if !DOS
 cmpw $183, first_case
 ja skip_183
 cmpw $183, last_case
 jb skip_183
.endif
 fninit
 call clear_payload
 movw $183, record
body_183:
 fldcw cw_600
 fldl double_a
 fidivl int32
end_183:
 call emit
skip_183:
.if !DOS
 cmpw $184, first_case
 ja skip_184
 cmpw $184, last_case
 jb skip_184
.endif
 fninit
 call clear_payload
 movw $184, record
body_184:
 fldcw cw_600
 fldl double_a
 fidivrl int32
end_184:
 call emit
skip_184:
.if !DOS
 cmpw $185, first_case
 ja skip_185
 cmpw $185, last_case
 jb skip_185
.endif
 fninit
 call clear_payload
 movw $185, record
body_185:
 fldcw cw_600
 fldl double_a
 fiadds int16
end_185:
 call emit
skip_185:
.if !DOS
 cmpw $186, first_case
 ja skip_186
 cmpw $186, last_case
 jb skip_186
.endif
 fninit
 call clear_payload
 movw $186, record
body_186:
 fldcw cw_600
 fldl double_a
 fimuls int16
end_186:
 call emit
skip_186:
.if !DOS
 cmpw $187, first_case
 ja skip_187
 cmpw $187, last_case
 jb skip_187
.endif
 fninit
 call clear_payload
 movw $187, record
body_187:
 fldcw cw_600
 fldl double_a
 ficoms int16
end_187:
 call emit
skip_187:
.if !DOS
 cmpw $188, first_case
 ja skip_188
 cmpw $188, last_case
 jb skip_188
.endif
 fninit
 call clear_payload
 movw $188, record
body_188:
 fldcw cw_600
 fldl double_a
 ficomps int16
end_188:
 call emit
skip_188:
.if !DOS
 cmpw $189, first_case
 ja skip_189
 cmpw $189, last_case
 jb skip_189
.endif
 fninit
 call clear_payload
 movw $189, record
body_189:
 fldcw cw_600
 fldl double_a
 fisubs int16
end_189:
 call emit
skip_189:
.if !DOS
 cmpw $190, first_case
 ja skip_190
 cmpw $190, last_case
 jb skip_190
.endif
 fninit
 call clear_payload
 movw $190, record
body_190:
 fldcw cw_600
 fldl double_a
 fisubrs int16
end_190:
 call emit
skip_190:
.if !DOS
 cmpw $191, first_case
 ja skip_191
 cmpw $191, last_case
 jb skip_191
.endif
 fninit
 call clear_payload
 movw $191, record
body_191:
 fldcw cw_600
 fldl double_a
 fidivs int16
end_191:
 call emit
skip_191:
.if !DOS
 cmpw $192, first_case
 ja skip_192
 cmpw $192, last_case
 jb skip_192
.endif
 fninit
 call clear_payload
 movw $192, record
body_192:
 fldcw cw_600
 fldl double_a
 fidivrs int16
end_192:
 call emit
skip_192:
.if !DOS
 cmpw $193, first_case
 ja skip_193
 cmpw $193, last_case
 jb skip_193
.endif
 fninit
 call clear_payload
 movw $193, record
body_193:
 fldcw cw_a00
 fldl double_a
 fadds single
end_193:
 call emit
skip_193:
.if !DOS
 cmpw $194, first_case
 ja skip_194
 cmpw $194, last_case
 jb skip_194
.endif
 fninit
 call clear_payload
 movw $194, record
body_194:
 fldcw cw_a00
 fldl double_a
 fmuls single
end_194:
 call emit
skip_194:
.if !DOS
 cmpw $195, first_case
 ja skip_195
 cmpw $195, last_case
 jb skip_195
.endif
 fninit
 call clear_payload
 movw $195, record
body_195:
 fldcw cw_a00
 fldl double_a
 fcoms single
end_195:
 call emit
skip_195:
.if !DOS
 cmpw $196, first_case
 ja skip_196
 cmpw $196, last_case
 jb skip_196
.endif
 fninit
 call clear_payload
 movw $196, record
body_196:
 fldcw cw_a00
 fldl double_a
 fcomps single
end_196:
 call emit
skip_196:
.if !DOS
 cmpw $197, first_case
 ja skip_197
 cmpw $197, last_case
 jb skip_197
.endif
 fninit
 call clear_payload
 movw $197, record
body_197:
 fldcw cw_a00
 fldl double_a
 fsubs single
end_197:
 call emit
skip_197:
.if !DOS
 cmpw $198, first_case
 ja skip_198
 cmpw $198, last_case
 jb skip_198
.endif
 fninit
 call clear_payload
 movw $198, record
body_198:
 fldcw cw_a00
 fldl double_a
 fsubrs single
end_198:
 call emit
skip_198:
.if !DOS
 cmpw $199, first_case
 ja skip_199
 cmpw $199, last_case
 jb skip_199
.endif
 fninit
 call clear_payload
 movw $199, record
body_199:
 fldcw cw_a00
 fldl double_a
 fdivs single
end_199:
 call emit
skip_199:
.if !DOS
 cmpw $200, first_case
 ja skip_200
 cmpw $200, last_case
 jb skip_200
.endif
 fninit
 call clear_payload
 movw $200, record
body_200:
 fldcw cw_a00
 fldl double_a
 fdivrs single
end_200:
 call emit
skip_200:
.if !DOS
 cmpw $201, first_case
 ja skip_201
 cmpw $201, last_case
 jb skip_201
.endif
 fninit
 call clear_payload
 movw $201, record
body_201:
 fldcw cw_a00
 fldl double_a
 faddl double
end_201:
 call emit
skip_201:
.if !DOS
 cmpw $202, first_case
 ja skip_202
 cmpw $202, last_case
 jb skip_202
.endif
 fninit
 call clear_payload
 movw $202, record
body_202:
 fldcw cw_a00
 fldl double_a
 fmull double
end_202:
 call emit
skip_202:
.if !DOS
 cmpw $203, first_case
 ja skip_203
 cmpw $203, last_case
 jb skip_203
.endif
 fninit
 call clear_payload
 movw $203, record
body_203:
 fldcw cw_a00
 fldl double_a
 fcoml double
end_203:
 call emit
skip_203:
.if !DOS
 cmpw $204, first_case
 ja skip_204
 cmpw $204, last_case
 jb skip_204
.endif
 fninit
 call clear_payload
 movw $204, record
body_204:
 fldcw cw_a00
 fldl double_a
 fcompl double
end_204:
 call emit
skip_204:
.if !DOS
 cmpw $205, first_case
 ja skip_205
 cmpw $205, last_case
 jb skip_205
.endif
 fninit
 call clear_payload
 movw $205, record
body_205:
 fldcw cw_a00
 fldl double_a
 fsubl double
end_205:
 call emit
skip_205:
.if !DOS
 cmpw $206, first_case
 ja skip_206
 cmpw $206, last_case
 jb skip_206
.endif
 fninit
 call clear_payload
 movw $206, record
body_206:
 fldcw cw_a00
 fldl double_a
 fsubrl double
end_206:
 call emit
skip_206:
.if !DOS
 cmpw $207, first_case
 ja skip_207
 cmpw $207, last_case
 jb skip_207
.endif
 fninit
 call clear_payload
 movw $207, record
body_207:
 fldcw cw_a00
 fldl double_a
 fdivl double
end_207:
 call emit
skip_207:
.if !DOS
 cmpw $208, first_case
 ja skip_208
 cmpw $208, last_case
 jb skip_208
.endif
 fninit
 call clear_payload
 movw $208, record
body_208:
 fldcw cw_a00
 fldl double_a
 fdivrl double
end_208:
 call emit
skip_208:
.if !DOS
 cmpw $209, first_case
 ja skip_209
 cmpw $209, last_case
 jb skip_209
.endif
 fninit
 call clear_payload
 movw $209, record
body_209:
 fldcw cw_a00
 fldl double_a
 fiaddl int32
end_209:
 call emit
skip_209:
.if !DOS
 cmpw $210, first_case
 ja skip_210
 cmpw $210, last_case
 jb skip_210
.endif
 fninit
 call clear_payload
 movw $210, record
body_210:
 fldcw cw_a00
 fldl double_a
 fimull int32
end_210:
 call emit
skip_210:
.if !DOS
 cmpw $211, first_case
 ja skip_211
 cmpw $211, last_case
 jb skip_211
.endif
 fninit
 call clear_payload
 movw $211, record
body_211:
 fldcw cw_a00
 fldl double_a
 ficoml int32
end_211:
 call emit
skip_211:
.if !DOS
 cmpw $212, first_case
 ja skip_212
 cmpw $212, last_case
 jb skip_212
.endif
 fninit
 call clear_payload
 movw $212, record
body_212:
 fldcw cw_a00
 fldl double_a
 ficompl int32
end_212:
 call emit
skip_212:
.if !DOS
 cmpw $213, first_case
 ja skip_213
 cmpw $213, last_case
 jb skip_213
.endif
 fninit
 call clear_payload
 movw $213, record
body_213:
 fldcw cw_a00
 fldl double_a
 fisubl int32
end_213:
 call emit
skip_213:
.if !DOS
 cmpw $214, first_case
 ja skip_214
 cmpw $214, last_case
 jb skip_214
.endif
 fninit
 call clear_payload
 movw $214, record
body_214:
 fldcw cw_a00
 fldl double_a
 fisubrl int32
end_214:
 call emit
skip_214:
.if !DOS
 cmpw $215, first_case
 ja skip_215
 cmpw $215, last_case
 jb skip_215
.endif
 fninit
 call clear_payload
 movw $215, record
body_215:
 fldcw cw_a00
 fldl double_a
 fidivl int32
end_215:
 call emit
skip_215:
.if !DOS
 cmpw $216, first_case
 ja skip_216
 cmpw $216, last_case
 jb skip_216
.endif
 fninit
 call clear_payload
 movw $216, record
body_216:
 fldcw cw_a00
 fldl double_a
 fidivrl int32
end_216:
 call emit
skip_216:
.if !DOS
 cmpw $217, first_case
 ja skip_217
 cmpw $217, last_case
 jb skip_217
.endif
 fninit
 call clear_payload
 movw $217, record
body_217:
 fldcw cw_a00
 fldl double_a
 fiadds int16
end_217:
 call emit
skip_217:
.if !DOS
 cmpw $218, first_case
 ja skip_218
 cmpw $218, last_case
 jb skip_218
.endif
 fninit
 call clear_payload
 movw $218, record
body_218:
 fldcw cw_a00
 fldl double_a
 fimuls int16
end_218:
 call emit
skip_218:
.if !DOS
 cmpw $219, first_case
 ja skip_219
 cmpw $219, last_case
 jb skip_219
.endif
 fninit
 call clear_payload
 movw $219, record
body_219:
 fldcw cw_a00
 fldl double_a
 ficoms int16
end_219:
 call emit
skip_219:
.if !DOS
 cmpw $220, first_case
 ja skip_220
 cmpw $220, last_case
 jb skip_220
.endif
 fninit
 call clear_payload
 movw $220, record
body_220:
 fldcw cw_a00
 fldl double_a
 ficomps int16
end_220:
 call emit
skip_220:
.if !DOS
 cmpw $221, first_case
 ja skip_221
 cmpw $221, last_case
 jb skip_221
.endif
 fninit
 call clear_payload
 movw $221, record
body_221:
 fldcw cw_a00
 fldl double_a
 fisubs int16
end_221:
 call emit
skip_221:
.if !DOS
 cmpw $222, first_case
 ja skip_222
 cmpw $222, last_case
 jb skip_222
.endif
 fninit
 call clear_payload
 movw $222, record
body_222:
 fldcw cw_a00
 fldl double_a
 fisubrs int16
end_222:
 call emit
skip_222:
.if !DOS
 cmpw $223, first_case
 ja skip_223
 cmpw $223, last_case
 jb skip_223
.endif
 fninit
 call clear_payload
 movw $223, record
body_223:
 fldcw cw_a00
 fldl double_a
 fidivs int16
end_223:
 call emit
skip_223:
.if !DOS
 cmpw $224, first_case
 ja skip_224
 cmpw $224, last_case
 jb skip_224
.endif
 fninit
 call clear_payload
 movw $224, record
body_224:
 fldcw cw_a00
 fldl double_a
 fidivrs int16
end_224:
 call emit
skip_224:
.if !DOS
 cmpw $225, first_case
 ja skip_225
 cmpw $225, last_case
 jb skip_225
.endif
 fninit
 call clear_payload
 movw $225, record
body_225:
 fldcw cw_e00
 fldl double_a
 fadds single
end_225:
 call emit
skip_225:
.if !DOS
 cmpw $226, first_case
 ja skip_226
 cmpw $226, last_case
 jb skip_226
.endif
 fninit
 call clear_payload
 movw $226, record
body_226:
 fldcw cw_e00
 fldl double_a
 fmuls single
end_226:
 call emit
skip_226:
.if !DOS
 cmpw $227, first_case
 ja skip_227
 cmpw $227, last_case
 jb skip_227
.endif
 fninit
 call clear_payload
 movw $227, record
body_227:
 fldcw cw_e00
 fldl double_a
 fcoms single
end_227:
 call emit
skip_227:
.if !DOS
 cmpw $228, first_case
 ja skip_228
 cmpw $228, last_case
 jb skip_228
.endif
 fninit
 call clear_payload
 movw $228, record
body_228:
 fldcw cw_e00
 fldl double_a
 fcomps single
end_228:
 call emit
skip_228:
.if !DOS
 cmpw $229, first_case
 ja skip_229
 cmpw $229, last_case
 jb skip_229
.endif
 fninit
 call clear_payload
 movw $229, record
body_229:
 fldcw cw_e00
 fldl double_a
 fsubs single
end_229:
 call emit
skip_229:
.if !DOS
 cmpw $230, first_case
 ja skip_230
 cmpw $230, last_case
 jb skip_230
.endif
 fninit
 call clear_payload
 movw $230, record
body_230:
 fldcw cw_e00
 fldl double_a
 fsubrs single
end_230:
 call emit
skip_230:
.if !DOS
 cmpw $231, first_case
 ja skip_231
 cmpw $231, last_case
 jb skip_231
.endif
 fninit
 call clear_payload
 movw $231, record
body_231:
 fldcw cw_e00
 fldl double_a
 fdivs single
end_231:
 call emit
skip_231:
.if !DOS
 cmpw $232, first_case
 ja skip_232
 cmpw $232, last_case
 jb skip_232
.endif
 fninit
 call clear_payload
 movw $232, record
body_232:
 fldcw cw_e00
 fldl double_a
 fdivrs single
end_232:
 call emit
skip_232:
.if !DOS
 cmpw $233, first_case
 ja skip_233
 cmpw $233, last_case
 jb skip_233
.endif
 fninit
 call clear_payload
 movw $233, record
body_233:
 fldcw cw_e00
 fldl double_a
 faddl double
end_233:
 call emit
skip_233:
.if !DOS
 cmpw $234, first_case
 ja skip_234
 cmpw $234, last_case
 jb skip_234
.endif
 fninit
 call clear_payload
 movw $234, record
body_234:
 fldcw cw_e00
 fldl double_a
 fmull double
end_234:
 call emit
skip_234:
.if !DOS
 cmpw $235, first_case
 ja skip_235
 cmpw $235, last_case
 jb skip_235
.endif
 fninit
 call clear_payload
 movw $235, record
body_235:
 fldcw cw_e00
 fldl double_a
 fcoml double
end_235:
 call emit
skip_235:
.if !DOS
 cmpw $236, first_case
 ja skip_236
 cmpw $236, last_case
 jb skip_236
.endif
 fninit
 call clear_payload
 movw $236, record
body_236:
 fldcw cw_e00
 fldl double_a
 fcompl double
end_236:
 call emit
skip_236:
.if !DOS
 cmpw $237, first_case
 ja skip_237
 cmpw $237, last_case
 jb skip_237
.endif
 fninit
 call clear_payload
 movw $237, record
body_237:
 fldcw cw_e00
 fldl double_a
 fsubl double
end_237:
 call emit
skip_237:
.if !DOS
 cmpw $238, first_case
 ja skip_238
 cmpw $238, last_case
 jb skip_238
.endif
 fninit
 call clear_payload
 movw $238, record
body_238:
 fldcw cw_e00
 fldl double_a
 fsubrl double
end_238:
 call emit
skip_238:
.if !DOS
 cmpw $239, first_case
 ja skip_239
 cmpw $239, last_case
 jb skip_239
.endif
 fninit
 call clear_payload
 movw $239, record
body_239:
 fldcw cw_e00
 fldl double_a
 fdivl double
end_239:
 call emit
skip_239:
.if !DOS
 cmpw $240, first_case
 ja skip_240
 cmpw $240, last_case
 jb skip_240
.endif
 fninit
 call clear_payload
 movw $240, record
body_240:
 fldcw cw_e00
 fldl double_a
 fdivrl double
end_240:
 call emit
skip_240:
.if !DOS
 cmpw $241, first_case
 ja skip_241
 cmpw $241, last_case
 jb skip_241
.endif
 fninit
 call clear_payload
 movw $241, record
body_241:
 fldcw cw_e00
 fldl double_a
 fiaddl int32
end_241:
 call emit
skip_241:
.if !DOS
 cmpw $242, first_case
 ja skip_242
 cmpw $242, last_case
 jb skip_242
.endif
 fninit
 call clear_payload
 movw $242, record
body_242:
 fldcw cw_e00
 fldl double_a
 fimull int32
end_242:
 call emit
skip_242:
.if !DOS
 cmpw $243, first_case
 ja skip_243
 cmpw $243, last_case
 jb skip_243
.endif
 fninit
 call clear_payload
 movw $243, record
body_243:
 fldcw cw_e00
 fldl double_a
 ficoml int32
end_243:
 call emit
skip_243:
.if !DOS
 cmpw $244, first_case
 ja skip_244
 cmpw $244, last_case
 jb skip_244
.endif
 fninit
 call clear_payload
 movw $244, record
body_244:
 fldcw cw_e00
 fldl double_a
 ficompl int32
end_244:
 call emit
skip_244:
.if !DOS
 cmpw $245, first_case
 ja skip_245
 cmpw $245, last_case
 jb skip_245
.endif
 fninit
 call clear_payload
 movw $245, record
body_245:
 fldcw cw_e00
 fldl double_a
 fisubl int32
end_245:
 call emit
skip_245:
.if !DOS
 cmpw $246, first_case
 ja skip_246
 cmpw $246, last_case
 jb skip_246
.endif
 fninit
 call clear_payload
 movw $246, record
body_246:
 fldcw cw_e00
 fldl double_a
 fisubrl int32
end_246:
 call emit
skip_246:
.if !DOS
 cmpw $247, first_case
 ja skip_247
 cmpw $247, last_case
 jb skip_247
.endif
 fninit
 call clear_payload
 movw $247, record
body_247:
 fldcw cw_e00
 fldl double_a
 fidivl int32
end_247:
 call emit
skip_247:
.if !DOS
 cmpw $248, first_case
 ja skip_248
 cmpw $248, last_case
 jb skip_248
.endif
 fninit
 call clear_payload
 movw $248, record
body_248:
 fldcw cw_e00
 fldl double_a
 fidivrl int32
end_248:
 call emit
skip_248:
.if !DOS
 cmpw $249, first_case
 ja skip_249
 cmpw $249, last_case
 jb skip_249
.endif
 fninit
 call clear_payload
 movw $249, record
body_249:
 fldcw cw_e00
 fldl double_a
 fiadds int16
end_249:
 call emit
skip_249:
.if !DOS
 cmpw $250, first_case
 ja skip_250
 cmpw $250, last_case
 jb skip_250
.endif
 fninit
 call clear_payload
 movw $250, record
body_250:
 fldcw cw_e00
 fldl double_a
 fimuls int16
end_250:
 call emit
skip_250:
.if !DOS
 cmpw $251, first_case
 ja skip_251
 cmpw $251, last_case
 jb skip_251
.endif
 fninit
 call clear_payload
 movw $251, record
body_251:
 fldcw cw_e00
 fldl double_a
 ficoms int16
end_251:
 call emit
skip_251:
.if !DOS
 cmpw $252, first_case
 ja skip_252
 cmpw $252, last_case
 jb skip_252
.endif
 fninit
 call clear_payload
 movw $252, record
body_252:
 fldcw cw_e00
 fldl double_a
 ficomps int16
end_252:
 call emit
skip_252:
.if !DOS
 cmpw $253, first_case
 ja skip_253
 cmpw $253, last_case
 jb skip_253
.endif
 fninit
 call clear_payload
 movw $253, record
body_253:
 fldcw cw_e00
 fldl double_a
 fisubs int16
end_253:
 call emit
skip_253:
.if !DOS
 cmpw $254, first_case
 ja skip_254
 cmpw $254, last_case
 jb skip_254
.endif
 fninit
 call clear_payload
 movw $254, record
body_254:
 fldcw cw_e00
 fldl double_a
 fisubrs int16
end_254:
 call emit
skip_254:
.if !DOS
 cmpw $255, first_case
 ja skip_255
 cmpw $255, last_case
 jb skip_255
.endif
 fninit
 call clear_payload
 movw $255, record
body_255:
 fldcw cw_e00
 fldl double_a
 fidivs int16
end_255:
 call emit
skip_255:
.if !DOS
 cmpw $256, first_case
 ja skip_256
 cmpw $256, last_case
 jb skip_256
.endif
 fninit
 call clear_payload
 movw $256, record
body_256:
 fldcw cw_e00
 fldl double_a
 fidivrs int16
end_256:
 call emit
skip_256:
.if !DOS
 cmpw $257, first_case
 ja skip_257
 cmpw $257, last_case
 jb skip_257
.endif
 fninit
 call clear_payload
 movw $257, record
body_257:
 fldcw cw_300
 fldl double_a
 fadds single
end_257:
 call emit
skip_257:
.if !DOS
 cmpw $258, first_case
 ja skip_258
 cmpw $258, last_case
 jb skip_258
.endif
 fninit
 call clear_payload
 movw $258, record
body_258:
 fldcw cw_300
 fldl double_a
 fmuls single
end_258:
 call emit
skip_258:
.if !DOS
 cmpw $259, first_case
 ja skip_259
 cmpw $259, last_case
 jb skip_259
.endif
 fninit
 call clear_payload
 movw $259, record
body_259:
 fldcw cw_300
 fldl double_a
 fcoms single
end_259:
 call emit
skip_259:
.if !DOS
 cmpw $260, first_case
 ja skip_260
 cmpw $260, last_case
 jb skip_260
.endif
 fninit
 call clear_payload
 movw $260, record
body_260:
 fldcw cw_300
 fldl double_a
 fcomps single
end_260:
 call emit
skip_260:
.if !DOS
 cmpw $261, first_case
 ja skip_261
 cmpw $261, last_case
 jb skip_261
.endif
 fninit
 call clear_payload
 movw $261, record
body_261:
 fldcw cw_300
 fldl double_a
 fsubs single
end_261:
 call emit
skip_261:
.if !DOS
 cmpw $262, first_case
 ja skip_262
 cmpw $262, last_case
 jb skip_262
.endif
 fninit
 call clear_payload
 movw $262, record
body_262:
 fldcw cw_300
 fldl double_a
 fsubrs single
end_262:
 call emit
skip_262:
.if !DOS
 cmpw $263, first_case
 ja skip_263
 cmpw $263, last_case
 jb skip_263
.endif
 fninit
 call clear_payload
 movw $263, record
body_263:
 fldcw cw_300
 fldl double_a
 fdivs single
end_263:
 call emit
skip_263:
.if !DOS
 cmpw $264, first_case
 ja skip_264
 cmpw $264, last_case
 jb skip_264
.endif
 fninit
 call clear_payload
 movw $264, record
body_264:
 fldcw cw_300
 fldl double_a
 fdivrs single
end_264:
 call emit
skip_264:
.if !DOS
 cmpw $265, first_case
 ja skip_265
 cmpw $265, last_case
 jb skip_265
.endif
 fninit
 call clear_payload
 movw $265, record
body_265:
 fldcw cw_300
 fldl double_a
 faddl double
end_265:
 call emit
skip_265:
.if !DOS
 cmpw $266, first_case
 ja skip_266
 cmpw $266, last_case
 jb skip_266
.endif
 fninit
 call clear_payload
 movw $266, record
body_266:
 fldcw cw_300
 fldl double_a
 fmull double
end_266:
 call emit
skip_266:
.if !DOS
 cmpw $267, first_case
 ja skip_267
 cmpw $267, last_case
 jb skip_267
.endif
 fninit
 call clear_payload
 movw $267, record
body_267:
 fldcw cw_300
 fldl double_a
 fcoml double
end_267:
 call emit
skip_267:
.if !DOS
 cmpw $268, first_case
 ja skip_268
 cmpw $268, last_case
 jb skip_268
.endif
 fninit
 call clear_payload
 movw $268, record
body_268:
 fldcw cw_300
 fldl double_a
 fcompl double
end_268:
 call emit
skip_268:
.if !DOS
 cmpw $269, first_case
 ja skip_269
 cmpw $269, last_case
 jb skip_269
.endif
 fninit
 call clear_payload
 movw $269, record
body_269:
 fldcw cw_300
 fldl double_a
 fsubl double
end_269:
 call emit
skip_269:
.if !DOS
 cmpw $270, first_case
 ja skip_270
 cmpw $270, last_case
 jb skip_270
.endif
 fninit
 call clear_payload
 movw $270, record
body_270:
 fldcw cw_300
 fldl double_a
 fsubrl double
end_270:
 call emit
skip_270:
.if !DOS
 cmpw $271, first_case
 ja skip_271
 cmpw $271, last_case
 jb skip_271
.endif
 fninit
 call clear_payload
 movw $271, record
body_271:
 fldcw cw_300
 fldl double_a
 fdivl double
end_271:
 call emit
skip_271:
.if !DOS
 cmpw $272, first_case
 ja skip_272
 cmpw $272, last_case
 jb skip_272
.endif
 fninit
 call clear_payload
 movw $272, record
body_272:
 fldcw cw_300
 fldl double_a
 fdivrl double
end_272:
 call emit
skip_272:
.if !DOS
 cmpw $273, first_case
 ja skip_273
 cmpw $273, last_case
 jb skip_273
.endif
 fninit
 call clear_payload
 movw $273, record
body_273:
 fldcw cw_300
 fldl double_a
 fiaddl int32
end_273:
 call emit
skip_273:
.if !DOS
 cmpw $274, first_case
 ja skip_274
 cmpw $274, last_case
 jb skip_274
.endif
 fninit
 call clear_payload
 movw $274, record
body_274:
 fldcw cw_300
 fldl double_a
 fimull int32
end_274:
 call emit
skip_274:
.if !DOS
 cmpw $275, first_case
 ja skip_275
 cmpw $275, last_case
 jb skip_275
.endif
 fninit
 call clear_payload
 movw $275, record
body_275:
 fldcw cw_300
 fldl double_a
 ficoml int32
end_275:
 call emit
skip_275:
.if !DOS
 cmpw $276, first_case
 ja skip_276
 cmpw $276, last_case
 jb skip_276
.endif
 fninit
 call clear_payload
 movw $276, record
body_276:
 fldcw cw_300
 fldl double_a
 ficompl int32
end_276:
 call emit
skip_276:
.if !DOS
 cmpw $277, first_case
 ja skip_277
 cmpw $277, last_case
 jb skip_277
.endif
 fninit
 call clear_payload
 movw $277, record
body_277:
 fldcw cw_300
 fldl double_a
 fisubl int32
end_277:
 call emit
skip_277:
.if !DOS
 cmpw $278, first_case
 ja skip_278
 cmpw $278, last_case
 jb skip_278
.endif
 fninit
 call clear_payload
 movw $278, record
body_278:
 fldcw cw_300
 fldl double_a
 fisubrl int32
end_278:
 call emit
skip_278:
.if !DOS
 cmpw $279, first_case
 ja skip_279
 cmpw $279, last_case
 jb skip_279
.endif
 fninit
 call clear_payload
 movw $279, record
body_279:
 fldcw cw_300
 fldl double_a
 fidivl int32
end_279:
 call emit
skip_279:
.if !DOS
 cmpw $280, first_case
 ja skip_280
 cmpw $280, last_case
 jb skip_280
.endif
 fninit
 call clear_payload
 movw $280, record
body_280:
 fldcw cw_300
 fldl double_a
 fidivrl int32
end_280:
 call emit
skip_280:
.if !DOS
 cmpw $281, first_case
 ja skip_281
 cmpw $281, last_case
 jb skip_281
.endif
 fninit
 call clear_payload
 movw $281, record
body_281:
 fldcw cw_300
 fldl double_a
 fiadds int16
end_281:
 call emit
skip_281:
.if !DOS
 cmpw $282, first_case
 ja skip_282
 cmpw $282, last_case
 jb skip_282
.endif
 fninit
 call clear_payload
 movw $282, record
body_282:
 fldcw cw_300
 fldl double_a
 fimuls int16
end_282:
 call emit
skip_282:
.if !DOS
 cmpw $283, first_case
 ja skip_283
 cmpw $283, last_case
 jb skip_283
.endif
 fninit
 call clear_payload
 movw $283, record
body_283:
 fldcw cw_300
 fldl double_a
 ficoms int16
end_283:
 call emit
skip_283:
.if !DOS
 cmpw $284, first_case
 ja skip_284
 cmpw $284, last_case
 jb skip_284
.endif
 fninit
 call clear_payload
 movw $284, record
body_284:
 fldcw cw_300
 fldl double_a
 ficomps int16
end_284:
 call emit
skip_284:
.if !DOS
 cmpw $285, first_case
 ja skip_285
 cmpw $285, last_case
 jb skip_285
.endif
 fninit
 call clear_payload
 movw $285, record
body_285:
 fldcw cw_300
 fldl double_a
 fisubs int16
end_285:
 call emit
skip_285:
.if !DOS
 cmpw $286, first_case
 ja skip_286
 cmpw $286, last_case
 jb skip_286
.endif
 fninit
 call clear_payload
 movw $286, record
body_286:
 fldcw cw_300
 fldl double_a
 fisubrs int16
end_286:
 call emit
skip_286:
.if !DOS
 cmpw $287, first_case
 ja skip_287
 cmpw $287, last_case
 jb skip_287
.endif
 fninit
 call clear_payload
 movw $287, record
body_287:
 fldcw cw_300
 fldl double_a
 fidivs int16
end_287:
 call emit
skip_287:
.if !DOS
 cmpw $288, first_case
 ja skip_288
 cmpw $288, last_case
 jb skip_288
.endif
 fninit
 call clear_payload
 movw $288, record
body_288:
 fldcw cw_300
 fldl double_a
 fidivrs int16
end_288:
 call emit
skip_288:
.if !DOS
 cmpw $289, first_case
 ja skip_289
 cmpw $289, last_case
 jb skip_289
.endif
 fninit
 call clear_payload
 movw $289, record
body_289:
 fldcw cw_700
 fldl double_a
 fadds single
end_289:
 call emit
skip_289:
.if !DOS
 cmpw $290, first_case
 ja skip_290
 cmpw $290, last_case
 jb skip_290
.endif
 fninit
 call clear_payload
 movw $290, record
body_290:
 fldcw cw_700
 fldl double_a
 fmuls single
end_290:
 call emit
skip_290:
.if !DOS
 cmpw $291, first_case
 ja skip_291
 cmpw $291, last_case
 jb skip_291
.endif
 fninit
 call clear_payload
 movw $291, record
body_291:
 fldcw cw_700
 fldl double_a
 fcoms single
end_291:
 call emit
skip_291:
.if !DOS
 cmpw $292, first_case
 ja skip_292
 cmpw $292, last_case
 jb skip_292
.endif
 fninit
 call clear_payload
 movw $292, record
body_292:
 fldcw cw_700
 fldl double_a
 fcomps single
end_292:
 call emit
skip_292:
.if !DOS
 cmpw $293, first_case
 ja skip_293
 cmpw $293, last_case
 jb skip_293
.endif
 fninit
 call clear_payload
 movw $293, record
body_293:
 fldcw cw_700
 fldl double_a
 fsubs single
end_293:
 call emit
skip_293:
.if !DOS
 cmpw $294, first_case
 ja skip_294
 cmpw $294, last_case
 jb skip_294
.endif
 fninit
 call clear_payload
 movw $294, record
body_294:
 fldcw cw_700
 fldl double_a
 fsubrs single
end_294:
 call emit
skip_294:
.if !DOS
 cmpw $295, first_case
 ja skip_295
 cmpw $295, last_case
 jb skip_295
.endif
 fninit
 call clear_payload
 movw $295, record
body_295:
 fldcw cw_700
 fldl double_a
 fdivs single
end_295:
 call emit
skip_295:
.if !DOS
 cmpw $296, first_case
 ja skip_296
 cmpw $296, last_case
 jb skip_296
.endif
 fninit
 call clear_payload
 movw $296, record
body_296:
 fldcw cw_700
 fldl double_a
 fdivrs single
end_296:
 call emit
skip_296:
.if !DOS
 cmpw $297, first_case
 ja skip_297
 cmpw $297, last_case
 jb skip_297
.endif
 fninit
 call clear_payload
 movw $297, record
body_297:
 fldcw cw_700
 fldl double_a
 faddl double
end_297:
 call emit
skip_297:
.if !DOS
 cmpw $298, first_case
 ja skip_298
 cmpw $298, last_case
 jb skip_298
.endif
 fninit
 call clear_payload
 movw $298, record
body_298:
 fldcw cw_700
 fldl double_a
 fmull double
end_298:
 call emit
skip_298:
.if !DOS
 cmpw $299, first_case
 ja skip_299
 cmpw $299, last_case
 jb skip_299
.endif
 fninit
 call clear_payload
 movw $299, record
body_299:
 fldcw cw_700
 fldl double_a
 fcoml double
end_299:
 call emit
skip_299:
.if !DOS
 cmpw $300, first_case
 ja skip_300
 cmpw $300, last_case
 jb skip_300
.endif
 fninit
 call clear_payload
 movw $300, record
body_300:
 fldcw cw_700
 fldl double_a
 fcompl double
end_300:
 call emit
skip_300:
.if !DOS
 cmpw $301, first_case
 ja skip_301
 cmpw $301, last_case
 jb skip_301
.endif
 fninit
 call clear_payload
 movw $301, record
body_301:
 fldcw cw_700
 fldl double_a
 fsubl double
end_301:
 call emit
skip_301:
.if !DOS
 cmpw $302, first_case
 ja skip_302
 cmpw $302, last_case
 jb skip_302
.endif
 fninit
 call clear_payload
 movw $302, record
body_302:
 fldcw cw_700
 fldl double_a
 fsubrl double
end_302:
 call emit
skip_302:
.if !DOS
 cmpw $303, first_case
 ja skip_303
 cmpw $303, last_case
 jb skip_303
.endif
 fninit
 call clear_payload
 movw $303, record
body_303:
 fldcw cw_700
 fldl double_a
 fdivl double
end_303:
 call emit
skip_303:
.if !DOS
 cmpw $304, first_case
 ja skip_304
 cmpw $304, last_case
 jb skip_304
.endif
 fninit
 call clear_payload
 movw $304, record
body_304:
 fldcw cw_700
 fldl double_a
 fdivrl double
end_304:
 call emit
skip_304:
.if !DOS
 cmpw $305, first_case
 ja skip_305
 cmpw $305, last_case
 jb skip_305
.endif
 fninit
 call clear_payload
 movw $305, record
body_305:
 fldcw cw_700
 fldl double_a
 fiaddl int32
end_305:
 call emit
skip_305:
.if !DOS
 cmpw $306, first_case
 ja skip_306
 cmpw $306, last_case
 jb skip_306
.endif
 fninit
 call clear_payload
 movw $306, record
body_306:
 fldcw cw_700
 fldl double_a
 fimull int32
end_306:
 call emit
skip_306:
.if !DOS
 cmpw $307, first_case
 ja skip_307
 cmpw $307, last_case
 jb skip_307
.endif
 fninit
 call clear_payload
 movw $307, record
body_307:
 fldcw cw_700
 fldl double_a
 ficoml int32
end_307:
 call emit
skip_307:
.if !DOS
 cmpw $308, first_case
 ja skip_308
 cmpw $308, last_case
 jb skip_308
.endif
 fninit
 call clear_payload
 movw $308, record
body_308:
 fldcw cw_700
 fldl double_a
 ficompl int32
end_308:
 call emit
skip_308:
.if !DOS
 cmpw $309, first_case
 ja skip_309
 cmpw $309, last_case
 jb skip_309
.endif
 fninit
 call clear_payload
 movw $309, record
body_309:
 fldcw cw_700
 fldl double_a
 fisubl int32
end_309:
 call emit
skip_309:
.if !DOS
 cmpw $310, first_case
 ja skip_310
 cmpw $310, last_case
 jb skip_310
.endif
 fninit
 call clear_payload
 movw $310, record
body_310:
 fldcw cw_700
 fldl double_a
 fisubrl int32
end_310:
 call emit
skip_310:
.if !DOS
 cmpw $311, first_case
 ja skip_311
 cmpw $311, last_case
 jb skip_311
.endif
 fninit
 call clear_payload
 movw $311, record
body_311:
 fldcw cw_700
 fldl double_a
 fidivl int32
end_311:
 call emit
skip_311:
.if !DOS
 cmpw $312, first_case
 ja skip_312
 cmpw $312, last_case
 jb skip_312
.endif
 fninit
 call clear_payload
 movw $312, record
body_312:
 fldcw cw_700
 fldl double_a
 fidivrl int32
end_312:
 call emit
skip_312:
.if !DOS
 cmpw $313, first_case
 ja skip_313
 cmpw $313, last_case
 jb skip_313
.endif
 fninit
 call clear_payload
 movw $313, record
body_313:
 fldcw cw_700
 fldl double_a
 fiadds int16
end_313:
 call emit
skip_313:
.if !DOS
 cmpw $314, first_case
 ja skip_314
 cmpw $314, last_case
 jb skip_314
.endif
 fninit
 call clear_payload
 movw $314, record
body_314:
 fldcw cw_700
 fldl double_a
 fimuls int16
end_314:
 call emit
skip_314:
.if !DOS
 cmpw $315, first_case
 ja skip_315
 cmpw $315, last_case
 jb skip_315
.endif
 fninit
 call clear_payload
 movw $315, record
body_315:
 fldcw cw_700
 fldl double_a
 ficoms int16
end_315:
 call emit
skip_315:
.if !DOS
 cmpw $316, first_case
 ja skip_316
 cmpw $316, last_case
 jb skip_316
.endif
 fninit
 call clear_payload
 movw $316, record
body_316:
 fldcw cw_700
 fldl double_a
 ficomps int16
end_316:
 call emit
skip_316:
.if !DOS
 cmpw $317, first_case
 ja skip_317
 cmpw $317, last_case
 jb skip_317
.endif
 fninit
 call clear_payload
 movw $317, record
body_317:
 fldcw cw_700
 fldl double_a
 fisubs int16
end_317:
 call emit
skip_317:
.if !DOS
 cmpw $318, first_case
 ja skip_318
 cmpw $318, last_case
 jb skip_318
.endif
 fninit
 call clear_payload
 movw $318, record
body_318:
 fldcw cw_700
 fldl double_a
 fisubrs int16
end_318:
 call emit
skip_318:
.if !DOS
 cmpw $319, first_case
 ja skip_319
 cmpw $319, last_case
 jb skip_319
.endif
 fninit
 call clear_payload
 movw $319, record
body_319:
 fldcw cw_700
 fldl double_a
 fidivs int16
end_319:
 call emit
skip_319:
.if !DOS
 cmpw $320, first_case
 ja skip_320
 cmpw $320, last_case
 jb skip_320
.endif
 fninit
 call clear_payload
 movw $320, record
body_320:
 fldcw cw_700
 fldl double_a
 fidivrs int16
end_320:
 call emit
skip_320:
.if !DOS
 cmpw $321, first_case
 ja skip_321
 cmpw $321, last_case
 jb skip_321
.endif
 fninit
 call clear_payload
 movw $321, record
body_321:
 fldcw cw_b00
 fldl double_a
 fadds single
end_321:
 call emit
skip_321:
.if !DOS
 cmpw $322, first_case
 ja skip_322
 cmpw $322, last_case
 jb skip_322
.endif
 fninit
 call clear_payload
 movw $322, record
body_322:
 fldcw cw_b00
 fldl double_a
 fmuls single
end_322:
 call emit
skip_322:
.if !DOS
 cmpw $323, first_case
 ja skip_323
 cmpw $323, last_case
 jb skip_323
.endif
 fninit
 call clear_payload
 movw $323, record
body_323:
 fldcw cw_b00
 fldl double_a
 fcoms single
end_323:
 call emit
skip_323:
.if !DOS
 cmpw $324, first_case
 ja skip_324
 cmpw $324, last_case
 jb skip_324
.endif
 fninit
 call clear_payload
 movw $324, record
body_324:
 fldcw cw_b00
 fldl double_a
 fcomps single
end_324:
 call emit
skip_324:
.if !DOS
 cmpw $325, first_case
 ja skip_325
 cmpw $325, last_case
 jb skip_325
.endif
 fninit
 call clear_payload
 movw $325, record
body_325:
 fldcw cw_b00
 fldl double_a
 fsubs single
end_325:
 call emit
skip_325:
.if !DOS
 cmpw $326, first_case
 ja skip_326
 cmpw $326, last_case
 jb skip_326
.endif
 fninit
 call clear_payload
 movw $326, record
body_326:
 fldcw cw_b00
 fldl double_a
 fsubrs single
end_326:
 call emit
skip_326:
.if !DOS
 cmpw $327, first_case
 ja skip_327
 cmpw $327, last_case
 jb skip_327
.endif
 fninit
 call clear_payload
 movw $327, record
body_327:
 fldcw cw_b00
 fldl double_a
 fdivs single
end_327:
 call emit
skip_327:
.if !DOS
 cmpw $328, first_case
 ja skip_328
 cmpw $328, last_case
 jb skip_328
.endif
 fninit
 call clear_payload
 movw $328, record
body_328:
 fldcw cw_b00
 fldl double_a
 fdivrs single
end_328:
 call emit
skip_328:
.if !DOS
 cmpw $329, first_case
 ja skip_329
 cmpw $329, last_case
 jb skip_329
.endif
 fninit
 call clear_payload
 movw $329, record
body_329:
 fldcw cw_b00
 fldl double_a
 faddl double
end_329:
 call emit
skip_329:
.if !DOS
 cmpw $330, first_case
 ja skip_330
 cmpw $330, last_case
 jb skip_330
.endif
 fninit
 call clear_payload
 movw $330, record
body_330:
 fldcw cw_b00
 fldl double_a
 fmull double
end_330:
 call emit
skip_330:
.if !DOS
 cmpw $331, first_case
 ja skip_331
 cmpw $331, last_case
 jb skip_331
.endif
 fninit
 call clear_payload
 movw $331, record
body_331:
 fldcw cw_b00
 fldl double_a
 fcoml double
end_331:
 call emit
skip_331:
.if !DOS
 cmpw $332, first_case
 ja skip_332
 cmpw $332, last_case
 jb skip_332
.endif
 fninit
 call clear_payload
 movw $332, record
body_332:
 fldcw cw_b00
 fldl double_a
 fcompl double
end_332:
 call emit
skip_332:
.if !DOS
 cmpw $333, first_case
 ja skip_333
 cmpw $333, last_case
 jb skip_333
.endif
 fninit
 call clear_payload
 movw $333, record
body_333:
 fldcw cw_b00
 fldl double_a
 fsubl double
end_333:
 call emit
skip_333:
.if !DOS
 cmpw $334, first_case
 ja skip_334
 cmpw $334, last_case
 jb skip_334
.endif
 fninit
 call clear_payload
 movw $334, record
body_334:
 fldcw cw_b00
 fldl double_a
 fsubrl double
end_334:
 call emit
skip_334:
.if !DOS
 cmpw $335, first_case
 ja skip_335
 cmpw $335, last_case
 jb skip_335
.endif
 fninit
 call clear_payload
 movw $335, record
body_335:
 fldcw cw_b00
 fldl double_a
 fdivl double
end_335:
 call emit
skip_335:
.if !DOS
 cmpw $336, first_case
 ja skip_336
 cmpw $336, last_case
 jb skip_336
.endif
 fninit
 call clear_payload
 movw $336, record
body_336:
 fldcw cw_b00
 fldl double_a
 fdivrl double
end_336:
 call emit
skip_336:
.if !DOS
 cmpw $337, first_case
 ja skip_337
 cmpw $337, last_case
 jb skip_337
.endif
 fninit
 call clear_payload
 movw $337, record
body_337:
 fldcw cw_b00
 fldl double_a
 fiaddl int32
end_337:
 call emit
skip_337:
.if !DOS
 cmpw $338, first_case
 ja skip_338
 cmpw $338, last_case
 jb skip_338
.endif
 fninit
 call clear_payload
 movw $338, record
body_338:
 fldcw cw_b00
 fldl double_a
 fimull int32
end_338:
 call emit
skip_338:
.if !DOS
 cmpw $339, first_case
 ja skip_339
 cmpw $339, last_case
 jb skip_339
.endif
 fninit
 call clear_payload
 movw $339, record
body_339:
 fldcw cw_b00
 fldl double_a
 ficoml int32
end_339:
 call emit
skip_339:
.if !DOS
 cmpw $340, first_case
 ja skip_340
 cmpw $340, last_case
 jb skip_340
.endif
 fninit
 call clear_payload
 movw $340, record
body_340:
 fldcw cw_b00
 fldl double_a
 ficompl int32
end_340:
 call emit
skip_340:
.if !DOS
 cmpw $341, first_case
 ja skip_341
 cmpw $341, last_case
 jb skip_341
.endif
 fninit
 call clear_payload
 movw $341, record
body_341:
 fldcw cw_b00
 fldl double_a
 fisubl int32
end_341:
 call emit
skip_341:
.if !DOS
 cmpw $342, first_case
 ja skip_342
 cmpw $342, last_case
 jb skip_342
.endif
 fninit
 call clear_payload
 movw $342, record
body_342:
 fldcw cw_b00
 fldl double_a
 fisubrl int32
end_342:
 call emit
skip_342:
.if !DOS
 cmpw $343, first_case
 ja skip_343
 cmpw $343, last_case
 jb skip_343
.endif
 fninit
 call clear_payload
 movw $343, record
body_343:
 fldcw cw_b00
 fldl double_a
 fidivl int32
end_343:
 call emit
skip_343:
.if !DOS
 cmpw $344, first_case
 ja skip_344
 cmpw $344, last_case
 jb skip_344
.endif
 fninit
 call clear_payload
 movw $344, record
body_344:
 fldcw cw_b00
 fldl double_a
 fidivrl int32
end_344:
 call emit
skip_344:
.if !DOS
 cmpw $345, first_case
 ja skip_345
 cmpw $345, last_case
 jb skip_345
.endif
 fninit
 call clear_payload
 movw $345, record
body_345:
 fldcw cw_b00
 fldl double_a
 fiadds int16
end_345:
 call emit
skip_345:
.if !DOS
 cmpw $346, first_case
 ja skip_346
 cmpw $346, last_case
 jb skip_346
.endif
 fninit
 call clear_payload
 movw $346, record
body_346:
 fldcw cw_b00
 fldl double_a
 fimuls int16
end_346:
 call emit
skip_346:
.if !DOS
 cmpw $347, first_case
 ja skip_347
 cmpw $347, last_case
 jb skip_347
.endif
 fninit
 call clear_payload
 movw $347, record
body_347:
 fldcw cw_b00
 fldl double_a
 ficoms int16
end_347:
 call emit
skip_347:
.if !DOS
 cmpw $348, first_case
 ja skip_348
 cmpw $348, last_case
 jb skip_348
.endif
 fninit
 call clear_payload
 movw $348, record
body_348:
 fldcw cw_b00
 fldl double_a
 ficomps int16
end_348:
 call emit
skip_348:
.if !DOS
 cmpw $349, first_case
 ja skip_349
 cmpw $349, last_case
 jb skip_349
.endif
 fninit
 call clear_payload
 movw $349, record
body_349:
 fldcw cw_b00
 fldl double_a
 fisubs int16
end_349:
 call emit
skip_349:
.if !DOS
 cmpw $350, first_case
 ja skip_350
 cmpw $350, last_case
 jb skip_350
.endif
 fninit
 call clear_payload
 movw $350, record
body_350:
 fldcw cw_b00
 fldl double_a
 fisubrs int16
end_350:
 call emit
skip_350:
.if !DOS
 cmpw $351, first_case
 ja skip_351
 cmpw $351, last_case
 jb skip_351
.endif
 fninit
 call clear_payload
 movw $351, record
body_351:
 fldcw cw_b00
 fldl double_a
 fidivs int16
end_351:
 call emit
skip_351:
.if !DOS
 cmpw $352, first_case
 ja skip_352
 cmpw $352, last_case
 jb skip_352
.endif
 fninit
 call clear_payload
 movw $352, record
body_352:
 fldcw cw_b00
 fldl double_a
 fidivrs int16
end_352:
 call emit
skip_352:
.if !DOS
 cmpw $353, first_case
 ja skip_353
 cmpw $353, last_case
 jb skip_353
.endif
 fninit
 call clear_payload
 movw $353, record
body_353:
 fldcw cw_f00
 fldl double_a
 fadds single
end_353:
 call emit
skip_353:
.if !DOS
 cmpw $354, first_case
 ja skip_354
 cmpw $354, last_case
 jb skip_354
.endif
 fninit
 call clear_payload
 movw $354, record
body_354:
 fldcw cw_f00
 fldl double_a
 fmuls single
end_354:
 call emit
skip_354:
.if !DOS
 cmpw $355, first_case
 ja skip_355
 cmpw $355, last_case
 jb skip_355
.endif
 fninit
 call clear_payload
 movw $355, record
body_355:
 fldcw cw_f00
 fldl double_a
 fcoms single
end_355:
 call emit
skip_355:
.if !DOS
 cmpw $356, first_case
 ja skip_356
 cmpw $356, last_case
 jb skip_356
.endif
 fninit
 call clear_payload
 movw $356, record
body_356:
 fldcw cw_f00
 fldl double_a
 fcomps single
end_356:
 call emit
skip_356:
.if !DOS
 cmpw $357, first_case
 ja skip_357
 cmpw $357, last_case
 jb skip_357
.endif
 fninit
 call clear_payload
 movw $357, record
body_357:
 fldcw cw_f00
 fldl double_a
 fsubs single
end_357:
 call emit
skip_357:
.if !DOS
 cmpw $358, first_case
 ja skip_358
 cmpw $358, last_case
 jb skip_358
.endif
 fninit
 call clear_payload
 movw $358, record
body_358:
 fldcw cw_f00
 fldl double_a
 fsubrs single
end_358:
 call emit
skip_358:
.if !DOS
 cmpw $359, first_case
 ja skip_359
 cmpw $359, last_case
 jb skip_359
.endif
 fninit
 call clear_payload
 movw $359, record
body_359:
 fldcw cw_f00
 fldl double_a
 fdivs single
end_359:
 call emit
skip_359:
.if !DOS
 cmpw $360, first_case
 ja skip_360
 cmpw $360, last_case
 jb skip_360
.endif
 fninit
 call clear_payload
 movw $360, record
body_360:
 fldcw cw_f00
 fldl double_a
 fdivrs single
end_360:
 call emit
skip_360:
.if !DOS
 cmpw $361, first_case
 ja skip_361
 cmpw $361, last_case
 jb skip_361
.endif
 fninit
 call clear_payload
 movw $361, record
body_361:
 fldcw cw_f00
 fldl double_a
 faddl double
end_361:
 call emit
skip_361:
.if !DOS
 cmpw $362, first_case
 ja skip_362
 cmpw $362, last_case
 jb skip_362
.endif
 fninit
 call clear_payload
 movw $362, record
body_362:
 fldcw cw_f00
 fldl double_a
 fmull double
end_362:
 call emit
skip_362:
.if !DOS
 cmpw $363, first_case
 ja skip_363
 cmpw $363, last_case
 jb skip_363
.endif
 fninit
 call clear_payload
 movw $363, record
body_363:
 fldcw cw_f00
 fldl double_a
 fcoml double
end_363:
 call emit
skip_363:
.if !DOS
 cmpw $364, first_case
 ja skip_364
 cmpw $364, last_case
 jb skip_364
.endif
 fninit
 call clear_payload
 movw $364, record
body_364:
 fldcw cw_f00
 fldl double_a
 fcompl double
end_364:
 call emit
skip_364:
.if !DOS
 cmpw $365, first_case
 ja skip_365
 cmpw $365, last_case
 jb skip_365
.endif
 fninit
 call clear_payload
 movw $365, record
body_365:
 fldcw cw_f00
 fldl double_a
 fsubl double
end_365:
 call emit
skip_365:
.if !DOS
 cmpw $366, first_case
 ja skip_366
 cmpw $366, last_case
 jb skip_366
.endif
 fninit
 call clear_payload
 movw $366, record
body_366:
 fldcw cw_f00
 fldl double_a
 fsubrl double
end_366:
 call emit
skip_366:
.if !DOS
 cmpw $367, first_case
 ja skip_367
 cmpw $367, last_case
 jb skip_367
.endif
 fninit
 call clear_payload
 movw $367, record
body_367:
 fldcw cw_f00
 fldl double_a
 fdivl double
end_367:
 call emit
skip_367:
.if !DOS
 cmpw $368, first_case
 ja skip_368
 cmpw $368, last_case
 jb skip_368
.endif
 fninit
 call clear_payload
 movw $368, record
body_368:
 fldcw cw_f00
 fldl double_a
 fdivrl double
end_368:
 call emit
skip_368:
.if !DOS
 cmpw $369, first_case
 ja skip_369
 cmpw $369, last_case
 jb skip_369
.endif
 fninit
 call clear_payload
 movw $369, record
body_369:
 fldcw cw_f00
 fldl double_a
 fiaddl int32
end_369:
 call emit
skip_369:
.if !DOS
 cmpw $370, first_case
 ja skip_370
 cmpw $370, last_case
 jb skip_370
.endif
 fninit
 call clear_payload
 movw $370, record
body_370:
 fldcw cw_f00
 fldl double_a
 fimull int32
end_370:
 call emit
skip_370:
.if !DOS
 cmpw $371, first_case
 ja skip_371
 cmpw $371, last_case
 jb skip_371
.endif
 fninit
 call clear_payload
 movw $371, record
body_371:
 fldcw cw_f00
 fldl double_a
 ficoml int32
end_371:
 call emit
skip_371:
.if !DOS
 cmpw $372, first_case
 ja skip_372
 cmpw $372, last_case
 jb skip_372
.endif
 fninit
 call clear_payload
 movw $372, record
body_372:
 fldcw cw_f00
 fldl double_a
 ficompl int32
end_372:
 call emit
skip_372:
.if !DOS
 cmpw $373, first_case
 ja skip_373
 cmpw $373, last_case
 jb skip_373
.endif
 fninit
 call clear_payload
 movw $373, record
body_373:
 fldcw cw_f00
 fldl double_a
 fisubl int32
end_373:
 call emit
skip_373:
.if !DOS
 cmpw $374, first_case
 ja skip_374
 cmpw $374, last_case
 jb skip_374
.endif
 fninit
 call clear_payload
 movw $374, record
body_374:
 fldcw cw_f00
 fldl double_a
 fisubrl int32
end_374:
 call emit
skip_374:
.if !DOS
 cmpw $375, first_case
 ja skip_375
 cmpw $375, last_case
 jb skip_375
.endif
 fninit
 call clear_payload
 movw $375, record
body_375:
 fldcw cw_f00
 fldl double_a
 fidivl int32
end_375:
 call emit
skip_375:
.if !DOS
 cmpw $376, first_case
 ja skip_376
 cmpw $376, last_case
 jb skip_376
.endif
 fninit
 call clear_payload
 movw $376, record
body_376:
 fldcw cw_f00
 fldl double_a
 fidivrl int32
end_376:
 call emit
skip_376:
.if !DOS
 cmpw $377, first_case
 ja skip_377
 cmpw $377, last_case
 jb skip_377
.endif
 fninit
 call clear_payload
 movw $377, record
body_377:
 fldcw cw_f00
 fldl double_a
 fiadds int16
end_377:
 call emit
skip_377:
.if !DOS
 cmpw $378, first_case
 ja skip_378
 cmpw $378, last_case
 jb skip_378
.endif
 fninit
 call clear_payload
 movw $378, record
body_378:
 fldcw cw_f00
 fldl double_a
 fimuls int16
end_378:
 call emit
skip_378:
.if !DOS
 cmpw $379, first_case
 ja skip_379
 cmpw $379, last_case
 jb skip_379
.endif
 fninit
 call clear_payload
 movw $379, record
body_379:
 fldcw cw_f00
 fldl double_a
 ficoms int16
end_379:
 call emit
skip_379:
.if !DOS
 cmpw $380, first_case
 ja skip_380
 cmpw $380, last_case
 jb skip_380
.endif
 fninit
 call clear_payload
 movw $380, record
body_380:
 fldcw cw_f00
 fldl double_a
 ficomps int16
end_380:
 call emit
skip_380:
.if !DOS
 cmpw $381, first_case
 ja skip_381
 cmpw $381, last_case
 jb skip_381
.endif
 fninit
 call clear_payload
 movw $381, record
body_381:
 fldcw cw_f00
 fldl double_a
 fisubs int16
end_381:
 call emit
skip_381:
.if !DOS
 cmpw $382, first_case
 ja skip_382
 cmpw $382, last_case
 jb skip_382
.endif
 fninit
 call clear_payload
 movw $382, record
body_382:
 fldcw cw_f00
 fldl double_a
 fisubrs int16
end_382:
 call emit
skip_382:
.if !DOS
 cmpw $383, first_case
 ja skip_383
 cmpw $383, last_case
 jb skip_383
.endif
 fninit
 call clear_payload
 movw $383, record
body_383:
 fldcw cw_f00
 fldl double_a
 fidivs int16
end_383:
 call emit
skip_383:
.if !DOS
 cmpw $384, first_case
 ja skip_384
 cmpw $384, last_case
 jb skip_384
.endif
 fninit
 call clear_payload
 movw $384, record
body_384:
 fldcw cw_f00
 fldl double_a
 fidivrs int16
end_384:
 call emit
skip_384:
.if !DOS
 cmpw $385, first_case
 ja skip_385
 cmpw $385, last_case
 jb skip_385
.endif
 fninit
 call clear_payload
 movw $385, record
body_385:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xc0
end_385:
 call emit
skip_385:
.if !DOS
 cmpw $386, first_case
 ja skip_386
 cmpw $386, last_case
 jb skip_386
.endif
 fninit
 call clear_payload
 movw $386, record
body_386:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xc1
end_386:
 call emit
skip_386:
.if !DOS
 cmpw $387, first_case
 ja skip_387
 cmpw $387, last_case
 jb skip_387
.endif
 fninit
 call clear_payload
 movw $387, record
body_387:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xc2
end_387:
 call emit
skip_387:
.if !DOS
 cmpw $388, first_case
 ja skip_388
 cmpw $388, last_case
 jb skip_388
.endif
 fninit
 call clear_payload
 movw $388, record
body_388:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xc3
end_388:
 call emit
skip_388:
.if !DOS
 cmpw $389, first_case
 ja skip_389
 cmpw $389, last_case
 jb skip_389
.endif
 fninit
 call clear_payload
 movw $389, record
body_389:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xc4
end_389:
 call emit
skip_389:
.if !DOS
 cmpw $390, first_case
 ja skip_390
 cmpw $390, last_case
 jb skip_390
.endif
 fninit
 call clear_payload
 movw $390, record
body_390:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xc5
end_390:
 call emit
skip_390:
.if !DOS
 cmpw $391, first_case
 ja skip_391
 cmpw $391, last_case
 jb skip_391
.endif
 fninit
 call clear_payload
 movw $391, record
body_391:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xc6
end_391:
 call emit
skip_391:
.if !DOS
 cmpw $392, first_case
 ja skip_392
 cmpw $392, last_case
 jb skip_392
.endif
 fninit
 call clear_payload
 movw $392, record
body_392:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xc7
end_392:
 call emit
skip_392:
.if !DOS
 cmpw $393, first_case
 ja skip_393
 cmpw $393, last_case
 jb skip_393
.endif
 fninit
 call clear_payload
 movw $393, record
body_393:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xc8
end_393:
 call emit
skip_393:
.if !DOS
 cmpw $394, first_case
 ja skip_394
 cmpw $394, last_case
 jb skip_394
.endif
 fninit
 call clear_payload
 movw $394, record
body_394:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xc9
end_394:
 call emit
skip_394:
.if !DOS
 cmpw $395, first_case
 ja skip_395
 cmpw $395, last_case
 jb skip_395
.endif
 fninit
 call clear_payload
 movw $395, record
body_395:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xca
end_395:
 call emit
skip_395:
.if !DOS
 cmpw $396, first_case
 ja skip_396
 cmpw $396, last_case
 jb skip_396
.endif
 fninit
 call clear_payload
 movw $396, record
body_396:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xcb
end_396:
 call emit
skip_396:
.if !DOS
 cmpw $397, first_case
 ja skip_397
 cmpw $397, last_case
 jb skip_397
.endif
 fninit
 call clear_payload
 movw $397, record
body_397:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xcc
end_397:
 call emit
skip_397:
.if !DOS
 cmpw $398, first_case
 ja skip_398
 cmpw $398, last_case
 jb skip_398
.endif
 fninit
 call clear_payload
 movw $398, record
body_398:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xcd
end_398:
 call emit
skip_398:
.if !DOS
 cmpw $399, first_case
 ja skip_399
 cmpw $399, last_case
 jb skip_399
.endif
 fninit
 call clear_payload
 movw $399, record
body_399:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xce
end_399:
 call emit
skip_399:
.if !DOS
 cmpw $400, first_case
 ja skip_400
 cmpw $400, last_case
 jb skip_400
.endif
 fninit
 call clear_payload
 movw $400, record
body_400:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xcf
end_400:
 call emit
skip_400:
.if !DOS
 cmpw $401, first_case
 ja skip_401
 cmpw $401, last_case
 jb skip_401
.endif
 fninit
 call clear_payload
 movw $401, record
body_401:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xd0
end_401:
 call emit
skip_401:
.if !DOS
 cmpw $402, first_case
 ja skip_402
 cmpw $402, last_case
 jb skip_402
.endif
 fninit
 call clear_payload
 movw $402, record
body_402:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xd1
end_402:
 call emit
skip_402:
.if !DOS
 cmpw $403, first_case
 ja skip_403
 cmpw $403, last_case
 jb skip_403
.endif
 fninit
 call clear_payload
 movw $403, record
body_403:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xd2
end_403:
 call emit
skip_403:
.if !DOS
 cmpw $404, first_case
 ja skip_404
 cmpw $404, last_case
 jb skip_404
.endif
 fninit
 call clear_payload
 movw $404, record
body_404:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xd3
end_404:
 call emit
skip_404:
.if !DOS
 cmpw $405, first_case
 ja skip_405
 cmpw $405, last_case
 jb skip_405
.endif
 fninit
 call clear_payload
 movw $405, record
body_405:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xd4
end_405:
 call emit
skip_405:
.if !DOS
 cmpw $406, first_case
 ja skip_406
 cmpw $406, last_case
 jb skip_406
.endif
 fninit
 call clear_payload
 movw $406, record
body_406:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xd5
end_406:
 call emit
skip_406:
.if !DOS
 cmpw $407, first_case
 ja skip_407
 cmpw $407, last_case
 jb skip_407
.endif
 fninit
 call clear_payload
 movw $407, record
body_407:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xd6
end_407:
 call emit
skip_407:
.if !DOS
 cmpw $408, first_case
 ja skip_408
 cmpw $408, last_case
 jb skip_408
.endif
 fninit
 call clear_payload
 movw $408, record
body_408:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xd7
end_408:
 call emit
skip_408:
.if !DOS
 cmpw $409, first_case
 ja skip_409
 cmpw $409, last_case
 jb skip_409
.endif
 fninit
 call clear_payload
 movw $409, record
body_409:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xd8
end_409:
 call emit
skip_409:
.if !DOS
 cmpw $410, first_case
 ja skip_410
 cmpw $410, last_case
 jb skip_410
.endif
 fninit
 call clear_payload
 movw $410, record
body_410:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xd9
end_410:
 call emit
skip_410:
.if !DOS
 cmpw $411, first_case
 ja skip_411
 cmpw $411, last_case
 jb skip_411
.endif
 fninit
 call clear_payload
 movw $411, record
body_411:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xda
end_411:
 call emit
skip_411:
.if !DOS
 cmpw $412, first_case
 ja skip_412
 cmpw $412, last_case
 jb skip_412
.endif
 fninit
 call clear_payload
 movw $412, record
body_412:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xdb
end_412:
 call emit
skip_412:
.if !DOS
 cmpw $413, first_case
 ja skip_413
 cmpw $413, last_case
 jb skip_413
.endif
 fninit
 call clear_payload
 movw $413, record
body_413:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xdc
end_413:
 call emit
skip_413:
.if !DOS
 cmpw $414, first_case
 ja skip_414
 cmpw $414, last_case
 jb skip_414
.endif
 fninit
 call clear_payload
 movw $414, record
body_414:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xdd
end_414:
 call emit
skip_414:
.if !DOS
 cmpw $415, first_case
 ja skip_415
 cmpw $415, last_case
 jb skip_415
.endif
 fninit
 call clear_payload
 movw $415, record
body_415:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xde
end_415:
 call emit
skip_415:
.if !DOS
 cmpw $416, first_case
 ja skip_416
 cmpw $416, last_case
 jb skip_416
.endif
 fninit
 call clear_payload
 movw $416, record
body_416:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xdf
end_416:
 call emit
skip_416:
.if !DOS
 cmpw $417, first_case
 ja skip_417
 cmpw $417, last_case
 jb skip_417
.endif
 fninit
 call clear_payload
 movw $417, record
body_417:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xe0
end_417:
 call emit
skip_417:
.if !DOS
 cmpw $418, first_case
 ja skip_418
 cmpw $418, last_case
 jb skip_418
.endif
 fninit
 call clear_payload
 movw $418, record
body_418:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xe1
end_418:
 call emit
skip_418:
.if !DOS
 cmpw $419, first_case
 ja skip_419
 cmpw $419, last_case
 jb skip_419
.endif
 fninit
 call clear_payload
 movw $419, record
body_419:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xe2
end_419:
 call emit
skip_419:
.if !DOS
 cmpw $420, first_case
 ja skip_420
 cmpw $420, last_case
 jb skip_420
.endif
 fninit
 call clear_payload
 movw $420, record
body_420:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xe3
end_420:
 call emit
skip_420:
.if !DOS
 cmpw $421, first_case
 ja skip_421
 cmpw $421, last_case
 jb skip_421
.endif
 fninit
 call clear_payload
 movw $421, record
body_421:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xe4
end_421:
 call emit
skip_421:
.if !DOS
 cmpw $422, first_case
 ja skip_422
 cmpw $422, last_case
 jb skip_422
.endif
 fninit
 call clear_payload
 movw $422, record
body_422:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xe5
end_422:
 call emit
skip_422:
.if !DOS
 cmpw $423, first_case
 ja skip_423
 cmpw $423, last_case
 jb skip_423
.endif
 fninit
 call clear_payload
 movw $423, record
body_423:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xe6
end_423:
 call emit
skip_423:
.if !DOS
 cmpw $424, first_case
 ja skip_424
 cmpw $424, last_case
 jb skip_424
.endif
 fninit
 call clear_payload
 movw $424, record
body_424:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xe7
end_424:
 call emit
skip_424:
.if !DOS
 cmpw $425, first_case
 ja skip_425
 cmpw $425, last_case
 jb skip_425
.endif
 fninit
 call clear_payload
 movw $425, record
body_425:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xe8
end_425:
 call emit
skip_425:
.if !DOS
 cmpw $426, first_case
 ja skip_426
 cmpw $426, last_case
 jb skip_426
.endif
 fninit
 call clear_payload
 movw $426, record
body_426:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xe9
end_426:
 call emit
skip_426:
.if !DOS
 cmpw $427, first_case
 ja skip_427
 cmpw $427, last_case
 jb skip_427
.endif
 fninit
 call clear_payload
 movw $427, record
body_427:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xea
end_427:
 call emit
skip_427:
.if !DOS
 cmpw $428, first_case
 ja skip_428
 cmpw $428, last_case
 jb skip_428
.endif
 fninit
 call clear_payload
 movw $428, record
body_428:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xeb
end_428:
 call emit
skip_428:
.if !DOS
 cmpw $429, first_case
 ja skip_429
 cmpw $429, last_case
 jb skip_429
.endif
 fninit
 call clear_payload
 movw $429, record
body_429:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xec
end_429:
 call emit
skip_429:
.if !DOS
 cmpw $430, first_case
 ja skip_430
 cmpw $430, last_case
 jb skip_430
.endif
 fninit
 call clear_payload
 movw $430, record
body_430:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xed
end_430:
 call emit
skip_430:
.if !DOS
 cmpw $431, first_case
 ja skip_431
 cmpw $431, last_case
 jb skip_431
.endif
 fninit
 call clear_payload
 movw $431, record
body_431:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xee
end_431:
 call emit
skip_431:
.if !DOS
 cmpw $432, first_case
 ja skip_432
 cmpw $432, last_case
 jb skip_432
.endif
 fninit
 call clear_payload
 movw $432, record
body_432:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xef
end_432:
 call emit
skip_432:
.if !DOS
 cmpw $433, first_case
 ja skip_433
 cmpw $433, last_case
 jb skip_433
.endif
 fninit
 call clear_payload
 movw $433, record
body_433:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xf0
end_433:
 call emit
skip_433:
.if !DOS
 cmpw $434, first_case
 ja skip_434
 cmpw $434, last_case
 jb skip_434
.endif
 fninit
 call clear_payload
 movw $434, record
body_434:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xf1
end_434:
 call emit
skip_434:
.if !DOS
 cmpw $435, first_case
 ja skip_435
 cmpw $435, last_case
 jb skip_435
.endif
 fninit
 call clear_payload
 movw $435, record
body_435:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xf2
end_435:
 call emit
skip_435:
.if !DOS
 cmpw $436, first_case
 ja skip_436
 cmpw $436, last_case
 jb skip_436
.endif
 fninit
 call clear_payload
 movw $436, record
body_436:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xf3
end_436:
 call emit
skip_436:
.if !DOS
 cmpw $437, first_case
 ja skip_437
 cmpw $437, last_case
 jb skip_437
.endif
 fninit
 call clear_payload
 movw $437, record
body_437:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xf4
end_437:
 call emit
skip_437:
.if !DOS
 cmpw $438, first_case
 ja skip_438
 cmpw $438, last_case
 jb skip_438
.endif
 fninit
 call clear_payload
 movw $438, record
body_438:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xf5
end_438:
 call emit
skip_438:
.if !DOS
 cmpw $439, first_case
 ja skip_439
 cmpw $439, last_case
 jb skip_439
.endif
 fninit
 call clear_payload
 movw $439, record
body_439:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xf6
end_439:
 call emit
skip_439:
.if !DOS
 cmpw $440, first_case
 ja skip_440
 cmpw $440, last_case
 jb skip_440
.endif
 fninit
 call clear_payload
 movw $440, record
body_440:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xf7
end_440:
 call emit
skip_440:
.if !DOS
 cmpw $441, first_case
 ja skip_441
 cmpw $441, last_case
 jb skip_441
.endif
 fninit
 call clear_payload
 movw $441, record
body_441:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xf8
end_441:
 call emit
skip_441:
.if !DOS
 cmpw $442, first_case
 ja skip_442
 cmpw $442, last_case
 jb skip_442
.endif
 fninit
 call clear_payload
 movw $442, record
body_442:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xf9
end_442:
 call emit
skip_442:
.if !DOS
 cmpw $443, first_case
 ja skip_443
 cmpw $443, last_case
 jb skip_443
.endif
 fninit
 call clear_payload
 movw $443, record
body_443:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xfa
end_443:
 call emit
skip_443:
.if !DOS
 cmpw $444, first_case
 ja skip_444
 cmpw $444, last_case
 jb skip_444
.endif
 fninit
 call clear_payload
 movw $444, record
body_444:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xfb
end_444:
 call emit
skip_444:
.if !DOS
 cmpw $445, first_case
 ja skip_445
 cmpw $445, last_case
 jb skip_445
.endif
 fninit
 call clear_payload
 movw $445, record
body_445:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xfc
end_445:
 call emit
skip_445:
.if !DOS
 cmpw $446, first_case
 ja skip_446
 cmpw $446, last_case
 jb skip_446
.endif
 fninit
 call clear_payload
 movw $446, record
body_446:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xfd
end_446:
 call emit
skip_446:
.if !DOS
 cmpw $447, first_case
 ja skip_447
 cmpw $447, last_case
 jb skip_447
.endif
 fninit
 call clear_payload
 movw $447, record
body_447:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xfe
end_447:
 call emit
skip_447:
.if !DOS
 cmpw $448, first_case
 ja skip_448
 cmpw $448, last_case
 jb skip_448
.endif
 fninit
 call clear_payload
 movw $448, record
body_448:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd8,0xff
end_448:
 call emit
skip_448:
.if !DOS
 cmpw $449, first_case
 ja skip_449
 cmpw $449, last_case
 jb skip_449
.endif
 fninit
 call clear_payload
 movw $449, record
body_449:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xc0
end_449:
 call emit
skip_449:
.if !DOS
 cmpw $450, first_case
 ja skip_450
 cmpw $450, last_case
 jb skip_450
.endif
 fninit
 call clear_payload
 movw $450, record
body_450:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xc1
end_450:
 call emit
skip_450:
.if !DOS
 cmpw $451, first_case
 ja skip_451
 cmpw $451, last_case
 jb skip_451
.endif
 fninit
 call clear_payload
 movw $451, record
body_451:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xc2
end_451:
 call emit
skip_451:
.if !DOS
 cmpw $452, first_case
 ja skip_452
 cmpw $452, last_case
 jb skip_452
.endif
 fninit
 call clear_payload
 movw $452, record
body_452:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xc3
end_452:
 call emit
skip_452:
.if !DOS
 cmpw $453, first_case
 ja skip_453
 cmpw $453, last_case
 jb skip_453
.endif
 fninit
 call clear_payload
 movw $453, record
body_453:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xc4
end_453:
 call emit
skip_453:
.if !DOS
 cmpw $454, first_case
 ja skip_454
 cmpw $454, last_case
 jb skip_454
.endif
 fninit
 call clear_payload
 movw $454, record
body_454:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xc5
end_454:
 call emit
skip_454:
.if !DOS
 cmpw $455, first_case
 ja skip_455
 cmpw $455, last_case
 jb skip_455
.endif
 fninit
 call clear_payload
 movw $455, record
body_455:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xc6
end_455:
 call emit
skip_455:
.if !DOS
 cmpw $456, first_case
 ja skip_456
 cmpw $456, last_case
 jb skip_456
.endif
 fninit
 call clear_payload
 movw $456, record
body_456:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xc7
end_456:
 call emit
skip_456:
.if !DOS
 cmpw $457, first_case
 ja skip_457
 cmpw $457, last_case
 jb skip_457
.endif
 fninit
 call clear_payload
 movw $457, record
body_457:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xc8
end_457:
 call emit
skip_457:
.if !DOS
 cmpw $458, first_case
 ja skip_458
 cmpw $458, last_case
 jb skip_458
.endif
 fninit
 call clear_payload
 movw $458, record
body_458:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xc9
end_458:
 call emit
skip_458:
.if !DOS
 cmpw $459, first_case
 ja skip_459
 cmpw $459, last_case
 jb skip_459
.endif
 fninit
 call clear_payload
 movw $459, record
body_459:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xca
end_459:
 call emit
skip_459:
.if !DOS
 cmpw $460, first_case
 ja skip_460
 cmpw $460, last_case
 jb skip_460
.endif
 fninit
 call clear_payload
 movw $460, record
body_460:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xcb
end_460:
 call emit
skip_460:
.if !DOS
 cmpw $461, first_case
 ja skip_461
 cmpw $461, last_case
 jb skip_461
.endif
 fninit
 call clear_payload
 movw $461, record
body_461:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xcc
end_461:
 call emit
skip_461:
.if !DOS
 cmpw $462, first_case
 ja skip_462
 cmpw $462, last_case
 jb skip_462
.endif
 fninit
 call clear_payload
 movw $462, record
body_462:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xcd
end_462:
 call emit
skip_462:
.if !DOS
 cmpw $463, first_case
 ja skip_463
 cmpw $463, last_case
 jb skip_463
.endif
 fninit
 call clear_payload
 movw $463, record
body_463:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xce
end_463:
 call emit
skip_463:
.if !DOS
 cmpw $464, first_case
 ja skip_464
 cmpw $464, last_case
 jb skip_464
.endif
 fninit
 call clear_payload
 movw $464, record
body_464:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xcf
end_464:
 call emit
skip_464:
.if !DOS
 cmpw $465, first_case
 ja skip_465
 cmpw $465, last_case
 jb skip_465
.endif
 fninit
 call clear_payload
 movw $465, record
body_465:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xe0
end_465:
 call emit
skip_465:
.if !DOS
 cmpw $466, first_case
 ja skip_466
 cmpw $466, last_case
 jb skip_466
.endif
 fninit
 call clear_payload
 movw $466, record
body_466:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xe1
end_466:
 call emit
skip_466:
.if !DOS
 cmpw $467, first_case
 ja skip_467
 cmpw $467, last_case
 jb skip_467
.endif
 fninit
 call clear_payload
 movw $467, record
body_467:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xe2
end_467:
 call emit
skip_467:
.if !DOS
 cmpw $468, first_case
 ja skip_468
 cmpw $468, last_case
 jb skip_468
.endif
 fninit
 call clear_payload
 movw $468, record
body_468:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xe3
end_468:
 call emit
skip_468:
.if !DOS
 cmpw $469, first_case
 ja skip_469
 cmpw $469, last_case
 jb skip_469
.endif
 fninit
 call clear_payload
 movw $469, record
body_469:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xe4
end_469:
 call emit
skip_469:
.if !DOS
 cmpw $470, first_case
 ja skip_470
 cmpw $470, last_case
 jb skip_470
.endif
 fninit
 call clear_payload
 movw $470, record
body_470:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xe5
end_470:
 call emit
skip_470:
.if !DOS
 cmpw $471, first_case
 ja skip_471
 cmpw $471, last_case
 jb skip_471
.endif
 fninit
 call clear_payload
 movw $471, record
body_471:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xe6
end_471:
 call emit
skip_471:
.if !DOS
 cmpw $472, first_case
 ja skip_472
 cmpw $472, last_case
 jb skip_472
.endif
 fninit
 call clear_payload
 movw $472, record
body_472:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xe7
end_472:
 call emit
skip_472:
.if !DOS
 cmpw $473, first_case
 ja skip_473
 cmpw $473, last_case
 jb skip_473
.endif
 fninit
 call clear_payload
 movw $473, record
body_473:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xe8
end_473:
 call emit
skip_473:
.if !DOS
 cmpw $474, first_case
 ja skip_474
 cmpw $474, last_case
 jb skip_474
.endif
 fninit
 call clear_payload
 movw $474, record
body_474:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xe9
end_474:
 call emit
skip_474:
.if !DOS
 cmpw $475, first_case
 ja skip_475
 cmpw $475, last_case
 jb skip_475
.endif
 fninit
 call clear_payload
 movw $475, record
body_475:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xea
end_475:
 call emit
skip_475:
.if !DOS
 cmpw $476, first_case
 ja skip_476
 cmpw $476, last_case
 jb skip_476
.endif
 fninit
 call clear_payload
 movw $476, record
body_476:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xeb
end_476:
 call emit
skip_476:
.if !DOS
 cmpw $477, first_case
 ja skip_477
 cmpw $477, last_case
 jb skip_477
.endif
 fninit
 call clear_payload
 movw $477, record
body_477:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xec
end_477:
 call emit
skip_477:
.if !DOS
 cmpw $478, first_case
 ja skip_478
 cmpw $478, last_case
 jb skip_478
.endif
 fninit
 call clear_payload
 movw $478, record
body_478:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xed
end_478:
 call emit
skip_478:
.if !DOS
 cmpw $479, first_case
 ja skip_479
 cmpw $479, last_case
 jb skip_479
.endif
 fninit
 call clear_payload
 movw $479, record
body_479:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xee
end_479:
 call emit
skip_479:
.if !DOS
 cmpw $480, first_case
 ja skip_480
 cmpw $480, last_case
 jb skip_480
.endif
 fninit
 call clear_payload
 movw $480, record
body_480:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xef
end_480:
 call emit
skip_480:
.if !DOS
 cmpw $481, first_case
 ja skip_481
 cmpw $481, last_case
 jb skip_481
.endif
 fninit
 call clear_payload
 movw $481, record
body_481:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xf0
end_481:
 call emit
skip_481:
.if !DOS
 cmpw $482, first_case
 ja skip_482
 cmpw $482, last_case
 jb skip_482
.endif
 fninit
 call clear_payload
 movw $482, record
body_482:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xf1
end_482:
 call emit
skip_482:
.if !DOS
 cmpw $483, first_case
 ja skip_483
 cmpw $483, last_case
 jb skip_483
.endif
 fninit
 call clear_payload
 movw $483, record
body_483:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xf2
end_483:
 call emit
skip_483:
.if !DOS
 cmpw $484, first_case
 ja skip_484
 cmpw $484, last_case
 jb skip_484
.endif
 fninit
 call clear_payload
 movw $484, record
body_484:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xf3
end_484:
 call emit
skip_484:
.if !DOS
 cmpw $485, first_case
 ja skip_485
 cmpw $485, last_case
 jb skip_485
.endif
 fninit
 call clear_payload
 movw $485, record
body_485:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xf4
end_485:
 call emit
skip_485:
.if !DOS
 cmpw $486, first_case
 ja skip_486
 cmpw $486, last_case
 jb skip_486
.endif
 fninit
 call clear_payload
 movw $486, record
body_486:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xf5
end_486:
 call emit
skip_486:
.if !DOS
 cmpw $487, first_case
 ja skip_487
 cmpw $487, last_case
 jb skip_487
.endif
 fninit
 call clear_payload
 movw $487, record
body_487:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xf6
end_487:
 call emit
skip_487:
.if !DOS
 cmpw $488, first_case
 ja skip_488
 cmpw $488, last_case
 jb skip_488
.endif
 fninit
 call clear_payload
 movw $488, record
body_488:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xf7
end_488:
 call emit
skip_488:
.if !DOS
 cmpw $489, first_case
 ja skip_489
 cmpw $489, last_case
 jb skip_489
.endif
 fninit
 call clear_payload
 movw $489, record
body_489:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xf8
end_489:
 call emit
skip_489:
.if !DOS
 cmpw $490, first_case
 ja skip_490
 cmpw $490, last_case
 jb skip_490
.endif
 fninit
 call clear_payload
 movw $490, record
body_490:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xf9
end_490:
 call emit
skip_490:
.if !DOS
 cmpw $491, first_case
 ja skip_491
 cmpw $491, last_case
 jb skip_491
.endif
 fninit
 call clear_payload
 movw $491, record
body_491:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xfa
end_491:
 call emit
skip_491:
.if !DOS
 cmpw $492, first_case
 ja skip_492
 cmpw $492, last_case
 jb skip_492
.endif
 fninit
 call clear_payload
 movw $492, record
body_492:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xfb
end_492:
 call emit
skip_492:
.if !DOS
 cmpw $493, first_case
 ja skip_493
 cmpw $493, last_case
 jb skip_493
.endif
 fninit
 call clear_payload
 movw $493, record
body_493:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xfc
end_493:
 call emit
skip_493:
.if !DOS
 cmpw $494, first_case
 ja skip_494
 cmpw $494, last_case
 jb skip_494
.endif
 fninit
 call clear_payload
 movw $494, record
body_494:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xfd
end_494:
 call emit
skip_494:
.if !DOS
 cmpw $495, first_case
 ja skip_495
 cmpw $495, last_case
 jb skip_495
.endif
 fninit
 call clear_payload
 movw $495, record
body_495:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xfe
end_495:
 call emit
skip_495:
.if !DOS
 cmpw $496, first_case
 ja skip_496
 cmpw $496, last_case
 jb skip_496
.endif
 fninit
 call clear_payload
 movw $496, record
body_496:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdc,0xff
end_496:
 call emit
skip_496:
.if !DOS
 cmpw $497, first_case
 ja skip_497
 cmpw $497, last_case
 jb skip_497
.endif
 fninit
 call clear_payload
 movw $497, record
body_497:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xc0
end_497:
 call emit
skip_497:
.if !DOS
 cmpw $498, first_case
 ja skip_498
 cmpw $498, last_case
 jb skip_498
.endif
 fninit
 call clear_payload
 movw $498, record
body_498:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xc1
end_498:
 call emit
skip_498:
.if !DOS
 cmpw $499, first_case
 ja skip_499
 cmpw $499, last_case
 jb skip_499
.endif
 fninit
 call clear_payload
 movw $499, record
body_499:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xc2
end_499:
 call emit
skip_499:
.if !DOS
 cmpw $500, first_case
 ja skip_500
 cmpw $500, last_case
 jb skip_500
.endif
 fninit
 call clear_payload
 movw $500, record
body_500:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xc3
end_500:
 call emit
skip_500:
.if !DOS
 cmpw $501, first_case
 ja skip_501
 cmpw $501, last_case
 jb skip_501
.endif
 fninit
 call clear_payload
 movw $501, record
body_501:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xc4
end_501:
 call emit
skip_501:
.if !DOS
 cmpw $502, first_case
 ja skip_502
 cmpw $502, last_case
 jb skip_502
.endif
 fninit
 call clear_payload
 movw $502, record
body_502:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xc5
end_502:
 call emit
skip_502:
.if !DOS
 cmpw $503, first_case
 ja skip_503
 cmpw $503, last_case
 jb skip_503
.endif
 fninit
 call clear_payload
 movw $503, record
body_503:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xc6
end_503:
 call emit
skip_503:
.if !DOS
 cmpw $504, first_case
 ja skip_504
 cmpw $504, last_case
 jb skip_504
.endif
 fninit
 call clear_payload
 movw $504, record
body_504:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xc7
end_504:
 call emit
skip_504:
.if !DOS
 cmpw $505, first_case
 ja skip_505
 cmpw $505, last_case
 jb skip_505
.endif
 fninit
 call clear_payload
 movw $505, record
body_505:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xc8
end_505:
 call emit
skip_505:
.if !DOS
 cmpw $506, first_case
 ja skip_506
 cmpw $506, last_case
 jb skip_506
.endif
 fninit
 call clear_payload
 movw $506, record
body_506:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xc9
end_506:
 call emit
skip_506:
.if !DOS
 cmpw $507, first_case
 ja skip_507
 cmpw $507, last_case
 jb skip_507
.endif
 fninit
 call clear_payload
 movw $507, record
body_507:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xca
end_507:
 call emit
skip_507:
.if !DOS
 cmpw $508, first_case
 ja skip_508
 cmpw $508, last_case
 jb skip_508
.endif
 fninit
 call clear_payload
 movw $508, record
body_508:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xcb
end_508:
 call emit
skip_508:
.if !DOS
 cmpw $509, first_case
 ja skip_509
 cmpw $509, last_case
 jb skip_509
.endif
 fninit
 call clear_payload
 movw $509, record
body_509:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xcc
end_509:
 call emit
skip_509:
.if !DOS
 cmpw $510, first_case
 ja skip_510
 cmpw $510, last_case
 jb skip_510
.endif
 fninit
 call clear_payload
 movw $510, record
body_510:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xcd
end_510:
 call emit
skip_510:
.if !DOS
 cmpw $511, first_case
 ja skip_511
 cmpw $511, last_case
 jb skip_511
.endif
 fninit
 call clear_payload
 movw $511, record
body_511:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xce
end_511:
 call emit
skip_511:
.if !DOS
 cmpw $512, first_case
 ja skip_512
 cmpw $512, last_case
 jb skip_512
.endif
 fninit
 call clear_payload
 movw $512, record
body_512:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xcf
end_512:
 call emit
skip_512:
.if !DOS
 cmpw $513, first_case
 ja skip_513
 cmpw $513, last_case
 jb skip_513
.endif
 fninit
 call clear_payload
 movw $513, record
body_513:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xe0
end_513:
 call emit
skip_513:
.if !DOS
 cmpw $514, first_case
 ja skip_514
 cmpw $514, last_case
 jb skip_514
.endif
 fninit
 call clear_payload
 movw $514, record
body_514:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xe1
end_514:
 call emit
skip_514:
.if !DOS
 cmpw $515, first_case
 ja skip_515
 cmpw $515, last_case
 jb skip_515
.endif
 fninit
 call clear_payload
 movw $515, record
body_515:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xe2
end_515:
 call emit
skip_515:
.if !DOS
 cmpw $516, first_case
 ja skip_516
 cmpw $516, last_case
 jb skip_516
.endif
 fninit
 call clear_payload
 movw $516, record
body_516:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xe3
end_516:
 call emit
skip_516:
.if !DOS
 cmpw $517, first_case
 ja skip_517
 cmpw $517, last_case
 jb skip_517
.endif
 fninit
 call clear_payload
 movw $517, record
body_517:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xe4
end_517:
 call emit
skip_517:
.if !DOS
 cmpw $518, first_case
 ja skip_518
 cmpw $518, last_case
 jb skip_518
.endif
 fninit
 call clear_payload
 movw $518, record
body_518:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xe5
end_518:
 call emit
skip_518:
.if !DOS
 cmpw $519, first_case
 ja skip_519
 cmpw $519, last_case
 jb skip_519
.endif
 fninit
 call clear_payload
 movw $519, record
body_519:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xe6
end_519:
 call emit
skip_519:
.if !DOS
 cmpw $520, first_case
 ja skip_520
 cmpw $520, last_case
 jb skip_520
.endif
 fninit
 call clear_payload
 movw $520, record
body_520:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xe7
end_520:
 call emit
skip_520:
.if !DOS
 cmpw $521, first_case
 ja skip_521
 cmpw $521, last_case
 jb skip_521
.endif
 fninit
 call clear_payload
 movw $521, record
body_521:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xe8
end_521:
 call emit
skip_521:
.if !DOS
 cmpw $522, first_case
 ja skip_522
 cmpw $522, last_case
 jb skip_522
.endif
 fninit
 call clear_payload
 movw $522, record
body_522:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xe9
end_522:
 call emit
skip_522:
.if !DOS
 cmpw $523, first_case
 ja skip_523
 cmpw $523, last_case
 jb skip_523
.endif
 fninit
 call clear_payload
 movw $523, record
body_523:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xea
end_523:
 call emit
skip_523:
.if !DOS
 cmpw $524, first_case
 ja skip_524
 cmpw $524, last_case
 jb skip_524
.endif
 fninit
 call clear_payload
 movw $524, record
body_524:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xeb
end_524:
 call emit
skip_524:
.if !DOS
 cmpw $525, first_case
 ja skip_525
 cmpw $525, last_case
 jb skip_525
.endif
 fninit
 call clear_payload
 movw $525, record
body_525:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xec
end_525:
 call emit
skip_525:
.if !DOS
 cmpw $526, first_case
 ja skip_526
 cmpw $526, last_case
 jb skip_526
.endif
 fninit
 call clear_payload
 movw $526, record
body_526:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xed
end_526:
 call emit
skip_526:
.if !DOS
 cmpw $527, first_case
 ja skip_527
 cmpw $527, last_case
 jb skip_527
.endif
 fninit
 call clear_payload
 movw $527, record
body_527:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xee
end_527:
 call emit
skip_527:
.if !DOS
 cmpw $528, first_case
 ja skip_528
 cmpw $528, last_case
 jb skip_528
.endif
 fninit
 call clear_payload
 movw $528, record
body_528:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xef
end_528:
 call emit
skip_528:
.if !DOS
 cmpw $529, first_case
 ja skip_529
 cmpw $529, last_case
 jb skip_529
.endif
 fninit
 call clear_payload
 movw $529, record
body_529:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xf0
end_529:
 call emit
skip_529:
.if !DOS
 cmpw $530, first_case
 ja skip_530
 cmpw $530, last_case
 jb skip_530
.endif
 fninit
 call clear_payload
 movw $530, record
body_530:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xf1
end_530:
 call emit
skip_530:
.if !DOS
 cmpw $531, first_case
 ja skip_531
 cmpw $531, last_case
 jb skip_531
.endif
 fninit
 call clear_payload
 movw $531, record
body_531:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xf2
end_531:
 call emit
skip_531:
.if !DOS
 cmpw $532, first_case
 ja skip_532
 cmpw $532, last_case
 jb skip_532
.endif
 fninit
 call clear_payload
 movw $532, record
body_532:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xf3
end_532:
 call emit
skip_532:
.if !DOS
 cmpw $533, first_case
 ja skip_533
 cmpw $533, last_case
 jb skip_533
.endif
 fninit
 call clear_payload
 movw $533, record
body_533:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xf4
end_533:
 call emit
skip_533:
.if !DOS
 cmpw $534, first_case
 ja skip_534
 cmpw $534, last_case
 jb skip_534
.endif
 fninit
 call clear_payload
 movw $534, record
body_534:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xf5
end_534:
 call emit
skip_534:
.if !DOS
 cmpw $535, first_case
 ja skip_535
 cmpw $535, last_case
 jb skip_535
.endif
 fninit
 call clear_payload
 movw $535, record
body_535:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xf6
end_535:
 call emit
skip_535:
.if !DOS
 cmpw $536, first_case
 ja skip_536
 cmpw $536, last_case
 jb skip_536
.endif
 fninit
 call clear_payload
 movw $536, record
body_536:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xf7
end_536:
 call emit
skip_536:
.if !DOS
 cmpw $537, first_case
 ja skip_537
 cmpw $537, last_case
 jb skip_537
.endif
 fninit
 call clear_payload
 movw $537, record
body_537:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xf8
end_537:
 call emit
skip_537:
.if !DOS
 cmpw $538, first_case
 ja skip_538
 cmpw $538, last_case
 jb skip_538
.endif
 fninit
 call clear_payload
 movw $538, record
body_538:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xf9
end_538:
 call emit
skip_538:
.if !DOS
 cmpw $539, first_case
 ja skip_539
 cmpw $539, last_case
 jb skip_539
.endif
 fninit
 call clear_payload
 movw $539, record
body_539:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xfa
end_539:
 call emit
skip_539:
.if !DOS
 cmpw $540, first_case
 ja skip_540
 cmpw $540, last_case
 jb skip_540
.endif
 fninit
 call clear_payload
 movw $540, record
body_540:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xfb
end_540:
 call emit
skip_540:
.if !DOS
 cmpw $541, first_case
 ja skip_541
 cmpw $541, last_case
 jb skip_541
.endif
 fninit
 call clear_payload
 movw $541, record
body_541:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xfc
end_541:
 call emit
skip_541:
.if !DOS
 cmpw $542, first_case
 ja skip_542
 cmpw $542, last_case
 jb skip_542
.endif
 fninit
 call clear_payload
 movw $542, record
body_542:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xfd
end_542:
 call emit
skip_542:
.if !DOS
 cmpw $543, first_case
 ja skip_543
 cmpw $543, last_case
 jb skip_543
.endif
 fninit
 call clear_payload
 movw $543, record
body_543:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xfe
end_543:
 call emit
skip_543:
.if !DOS
 cmpw $544, first_case
 ja skip_544
 cmpw $544, last_case
 jb skip_544
.endif
 fninit
 call clear_payload
 movw $544, record
body_544:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xde,0xff
end_544:
 call emit
skip_544:
.if !DOS
 cmpw $545, first_case
 ja skip_545
 cmpw $545, last_case
 jb skip_545
.endif
 fninit
 call clear_payload
 movw $545, record
body_545:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc0
end_545:
 call emit
skip_545:
.if !DOS
 cmpw $546, first_case
 ja skip_546
 cmpw $546, last_case
 jb skip_546
.endif
 fninit
 call clear_payload
 movw $546, record
body_546:
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc0
end_546:
 call emit
skip_546:
.if !DOS
 cmpw $547, first_case
 ja skip_547
 cmpw $547, last_case
 jb skip_547
.endif
 fninit
 call clear_payload
 movw $547, record
body_547:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc8
end_547:
 call emit
skip_547:
.if !DOS
 cmpw $548, first_case
 ja skip_548
 cmpw $548, last_case
 jb skip_548
.endif
 fninit
 call clear_payload
 movw $548, record
body_548:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xc0
end_548:
 call emit
skip_548:
.if !DOS
 cmpw $549, first_case
 ja skip_549
 cmpw $549, last_case
 jb skip_549
.endif
 fninit
 call clear_payload
 movw $549, record
body_549:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xd0
end_549:
 call emit
skip_549:
.if !DOS
 cmpw $550, first_case
 ja skip_550
 cmpw $550, last_case
 jb skip_550
.endif
 fninit
 call clear_payload
 movw $550, record
body_550:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xd8
end_550:
 call emit
skip_550:
.if !DOS
 cmpw $551, first_case
 ja skip_551
 cmpw $551, last_case
 jb skip_551
.endif
 fninit
 call clear_payload
 movw $551, record
body_551:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xe0
end_551:
 call emit
skip_551:
.if !DOS
 cmpw $552, first_case
 ja skip_552
 cmpw $552, last_case
 jb skip_552
.endif
 fninit
 call clear_payload
 movw $552, record
body_552:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xe8
end_552:
 call emit
skip_552:
.if !DOS
 cmpw $553, first_case
 ja skip_553
 cmpw $553, last_case
 jb skip_553
.endif
 fninit
 call clear_payload
 movw $553, record
body_553:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc1
end_553:
 call emit
skip_553:
.if !DOS
 cmpw $554, first_case
 ja skip_554
 cmpw $554, last_case
 jb skip_554
.endif
 fninit
 call clear_payload
 movw $554, record
body_554:
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc1
end_554:
 call emit
skip_554:
.if !DOS
 cmpw $555, first_case
 ja skip_555
 cmpw $555, last_case
 jb skip_555
.endif
 fninit
 call clear_payload
 movw $555, record
body_555:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc9
end_555:
 call emit
skip_555:
.if !DOS
 cmpw $556, first_case
 ja skip_556
 cmpw $556, last_case
 jb skip_556
.endif
 fninit
 call clear_payload
 movw $556, record
body_556:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xc1
end_556:
 call emit
skip_556:
.if !DOS
 cmpw $557, first_case
 ja skip_557
 cmpw $557, last_case
 jb skip_557
.endif
 fninit
 call clear_payload
 movw $557, record
body_557:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xd1
end_557:
 call emit
skip_557:
.if !DOS
 cmpw $558, first_case
 ja skip_558
 cmpw $558, last_case
 jb skip_558
.endif
 fninit
 call clear_payload
 movw $558, record
body_558:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xd9
end_558:
 call emit
skip_558:
.if !DOS
 cmpw $559, first_case
 ja skip_559
 cmpw $559, last_case
 jb skip_559
.endif
 fninit
 call clear_payload
 movw $559, record
body_559:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xe1
end_559:
 call emit
skip_559:
.if !DOS
 cmpw $560, first_case
 ja skip_560
 cmpw $560, last_case
 jb skip_560
.endif
 fninit
 call clear_payload
 movw $560, record
body_560:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xe9
end_560:
 call emit
skip_560:
.if !DOS
 cmpw $561, first_case
 ja skip_561
 cmpw $561, last_case
 jb skip_561
.endif
 fninit
 call clear_payload
 movw $561, record
body_561:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc2
end_561:
 call emit
skip_561:
.if !DOS
 cmpw $562, first_case
 ja skip_562
 cmpw $562, last_case
 jb skip_562
.endif
 fninit
 call clear_payload
 movw $562, record
body_562:
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc2
end_562:
 call emit
skip_562:
.if !DOS
 cmpw $563, first_case
 ja skip_563
 cmpw $563, last_case
 jb skip_563
.endif
 fninit
 call clear_payload
 movw $563, record
body_563:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xca
end_563:
 call emit
skip_563:
.if !DOS
 cmpw $564, first_case
 ja skip_564
 cmpw $564, last_case
 jb skip_564
.endif
 fninit
 call clear_payload
 movw $564, record
body_564:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xc2
end_564:
 call emit
skip_564:
.if !DOS
 cmpw $565, first_case
 ja skip_565
 cmpw $565, last_case
 jb skip_565
.endif
 fninit
 call clear_payload
 movw $565, record
body_565:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xd2
end_565:
 call emit
skip_565:
.if !DOS
 cmpw $566, first_case
 ja skip_566
 cmpw $566, last_case
 jb skip_566
.endif
 fninit
 call clear_payload
 movw $566, record
body_566:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xda
end_566:
 call emit
skip_566:
.if !DOS
 cmpw $567, first_case
 ja skip_567
 cmpw $567, last_case
 jb skip_567
.endif
 fninit
 call clear_payload
 movw $567, record
body_567:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xe2
end_567:
 call emit
skip_567:
.if !DOS
 cmpw $568, first_case
 ja skip_568
 cmpw $568, last_case
 jb skip_568
.endif
 fninit
 call clear_payload
 movw $568, record
body_568:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xea
end_568:
 call emit
skip_568:
.if !DOS
 cmpw $569, first_case
 ja skip_569
 cmpw $569, last_case
 jb skip_569
.endif
 fninit
 call clear_payload
 movw $569, record
body_569:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc3
end_569:
 call emit
skip_569:
.if !DOS
 cmpw $570, first_case
 ja skip_570
 cmpw $570, last_case
 jb skip_570
.endif
 fninit
 call clear_payload
 movw $570, record
body_570:
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc3
end_570:
 call emit
skip_570:
.if !DOS
 cmpw $571, first_case
 ja skip_571
 cmpw $571, last_case
 jb skip_571
.endif
 fninit
 call clear_payload
 movw $571, record
body_571:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xcb
end_571:
 call emit
skip_571:
.if !DOS
 cmpw $572, first_case
 ja skip_572
 cmpw $572, last_case
 jb skip_572
.endif
 fninit
 call clear_payload
 movw $572, record
body_572:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xc3
end_572:
 call emit
skip_572:
.if !DOS
 cmpw $573, first_case
 ja skip_573
 cmpw $573, last_case
 jb skip_573
.endif
 fninit
 call clear_payload
 movw $573, record
body_573:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xd3
end_573:
 call emit
skip_573:
.if !DOS
 cmpw $574, first_case
 ja skip_574
 cmpw $574, last_case
 jb skip_574
.endif
 fninit
 call clear_payload
 movw $574, record
body_574:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xdb
end_574:
 call emit
skip_574:
.if !DOS
 cmpw $575, first_case
 ja skip_575
 cmpw $575, last_case
 jb skip_575
.endif
 fninit
 call clear_payload
 movw $575, record
body_575:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xe3
end_575:
 call emit
skip_575:
.if !DOS
 cmpw $576, first_case
 ja skip_576
 cmpw $576, last_case
 jb skip_576
.endif
 fninit
 call clear_payload
 movw $576, record
body_576:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xeb
end_576:
 call emit
skip_576:
.if !DOS
 cmpw $577, first_case
 ja skip_577
 cmpw $577, last_case
 jb skip_577
.endif
 fninit
 call clear_payload
 movw $577, record
body_577:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc4
end_577:
 call emit
skip_577:
.if !DOS
 cmpw $578, first_case
 ja skip_578
 cmpw $578, last_case
 jb skip_578
.endif
 fninit
 call clear_payload
 movw $578, record
body_578:
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc4
end_578:
 call emit
skip_578:
.if !DOS
 cmpw $579, first_case
 ja skip_579
 cmpw $579, last_case
 jb skip_579
.endif
 fninit
 call clear_payload
 movw $579, record
body_579:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xcc
end_579:
 call emit
skip_579:
.if !DOS
 cmpw $580, first_case
 ja skip_580
 cmpw $580, last_case
 jb skip_580
.endif
 fninit
 call clear_payload
 movw $580, record
body_580:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xc4
end_580:
 call emit
skip_580:
.if !DOS
 cmpw $581, first_case
 ja skip_581
 cmpw $581, last_case
 jb skip_581
.endif
 fninit
 call clear_payload
 movw $581, record
body_581:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xd4
end_581:
 call emit
skip_581:
.if !DOS
 cmpw $582, first_case
 ja skip_582
 cmpw $582, last_case
 jb skip_582
.endif
 fninit
 call clear_payload
 movw $582, record
body_582:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xdc
end_582:
 call emit
skip_582:
.if !DOS
 cmpw $583, first_case
 ja skip_583
 cmpw $583, last_case
 jb skip_583
.endif
 fninit
 call clear_payload
 movw $583, record
body_583:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xe4
end_583:
 call emit
skip_583:
.if !DOS
 cmpw $584, first_case
 ja skip_584
 cmpw $584, last_case
 jb skip_584
.endif
 fninit
 call clear_payload
 movw $584, record
body_584:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xec
end_584:
 call emit
skip_584:
.if !DOS
 cmpw $585, first_case
 ja skip_585
 cmpw $585, last_case
 jb skip_585
.endif
 fninit
 call clear_payload
 movw $585, record
body_585:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc5
end_585:
 call emit
skip_585:
.if !DOS
 cmpw $586, first_case
 ja skip_586
 cmpw $586, last_case
 jb skip_586
.endif
 fninit
 call clear_payload
 movw $586, record
body_586:
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc5
end_586:
 call emit
skip_586:
.if !DOS
 cmpw $587, first_case
 ja skip_587
 cmpw $587, last_case
 jb skip_587
.endif
 fninit
 call clear_payload
 movw $587, record
body_587:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xcd
end_587:
 call emit
skip_587:
.if !DOS
 cmpw $588, first_case
 ja skip_588
 cmpw $588, last_case
 jb skip_588
.endif
 fninit
 call clear_payload
 movw $588, record
body_588:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xc5
end_588:
 call emit
skip_588:
.if !DOS
 cmpw $589, first_case
 ja skip_589
 cmpw $589, last_case
 jb skip_589
.endif
 fninit
 call clear_payload
 movw $589, record
body_589:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xd5
end_589:
 call emit
skip_589:
.if !DOS
 cmpw $590, first_case
 ja skip_590
 cmpw $590, last_case
 jb skip_590
.endif
 fninit
 call clear_payload
 movw $590, record
body_590:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xdd
end_590:
 call emit
skip_590:
.if !DOS
 cmpw $591, first_case
 ja skip_591
 cmpw $591, last_case
 jb skip_591
.endif
 fninit
 call clear_payload
 movw $591, record
body_591:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xe5
end_591:
 call emit
skip_591:
.if !DOS
 cmpw $592, first_case
 ja skip_592
 cmpw $592, last_case
 jb skip_592
.endif
 fninit
 call clear_payload
 movw $592, record
body_592:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xed
end_592:
 call emit
skip_592:
.if !DOS
 cmpw $593, first_case
 ja skip_593
 cmpw $593, last_case
 jb skip_593
.endif
 fninit
 call clear_payload
 movw $593, record
body_593:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc6
end_593:
 call emit
skip_593:
.if !DOS
 cmpw $594, first_case
 ja skip_594
 cmpw $594, last_case
 jb skip_594
.endif
 fninit
 call clear_payload
 movw $594, record
body_594:
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc6
end_594:
 call emit
skip_594:
.if !DOS
 cmpw $595, first_case
 ja skip_595
 cmpw $595, last_case
 jb skip_595
.endif
 fninit
 call clear_payload
 movw $595, record
body_595:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xce
end_595:
 call emit
skip_595:
.if !DOS
 cmpw $596, first_case
 ja skip_596
 cmpw $596, last_case
 jb skip_596
.endif
 fninit
 call clear_payload
 movw $596, record
body_596:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xc6
end_596:
 call emit
skip_596:
.if !DOS
 cmpw $597, first_case
 ja skip_597
 cmpw $597, last_case
 jb skip_597
.endif
 fninit
 call clear_payload
 movw $597, record
body_597:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xd6
end_597:
 call emit
skip_597:
.if !DOS
 cmpw $598, first_case
 ja skip_598
 cmpw $598, last_case
 jb skip_598
.endif
 fninit
 call clear_payload
 movw $598, record
body_598:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xde
end_598:
 call emit
skip_598:
.if !DOS
 cmpw $599, first_case
 ja skip_599
 cmpw $599, last_case
 jb skip_599
.endif
 fninit
 call clear_payload
 movw $599, record
body_599:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xe6
end_599:
 call emit
skip_599:
.if !DOS
 cmpw $600, first_case
 ja skip_600
 cmpw $600, last_case
 jb skip_600
.endif
 fninit
 call clear_payload
 movw $600, record
body_600:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xee
end_600:
 call emit
skip_600:
.if !DOS
 cmpw $601, first_case
 ja skip_601
 cmpw $601, last_case
 jb skip_601
.endif
 fninit
 call clear_payload
 movw $601, record
body_601:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xc7
end_601:
 call emit
skip_601:
.if !DOS
 cmpw $602, first_case
 ja skip_602
 cmpw $602, last_case
 jb skip_602
.endif
 fninit
 call clear_payload
 movw $602, record
body_602:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xd9,0xcf
end_602:
 call emit
skip_602:
.if !DOS
 cmpw $603, first_case
 ja skip_603
 cmpw $603, last_case
 jb skip_603
.endif
 fninit
 call clear_payload
 movw $603, record
body_603:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xc7
end_603:
 call emit
skip_603:
.if !DOS
 cmpw $604, first_case
 ja skip_604
 cmpw $604, last_case
 jb skip_604
.endif
 fninit
 call clear_payload
 movw $604, record
body_604:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xd7
end_604:
 call emit
skip_604:
.if !DOS
 cmpw $605, first_case
 ja skip_605
 cmpw $605, last_case
 jb skip_605
.endif
 fninit
 call clear_payload
 movw $605, record
body_605:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xdf
end_605:
 call emit
skip_605:
.if !DOS
 cmpw $606, first_case
 ja skip_606
 cmpw $606, last_case
 jb skip_606
.endif
 fninit
 call clear_payload
 movw $606, record
body_606:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xe7
end_606:
 call emit
skip_606:
.if !DOS
 cmpw $607, first_case
 ja skip_607
 cmpw $607, last_case
 jb skip_607
.endif
 fninit
 call clear_payload
 movw $607, record
body_607:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 .byte 0xdd,0xef
end_607:
 call emit
skip_607:
.if !DOS
 cmpw $608, first_case
 ja skip_608
 cmpw $608, last_case
 jb skip_608
.endif
 fninit
 call clear_payload
 movw $608, record
body_608:
 fld1
 fldl neg
 .byte 0xde,0xd9
end_608:
 call emit
skip_608:
.if !DOS
 cmpw $609, first_case
 ja skip_609
 cmpw $609, last_case
 jb skip_609
.endif
 fninit
 call clear_payload
 movw $609, record
body_609:
 fld1
 fldl neg
 .byte 0xda,0xe9
end_609:
 call emit
skip_609:
.if !DOS
 cmpw $610, first_case
 ja skip_610
 cmpw $610, last_case
 jb skip_610
.endif
 fninit
 call clear_payload
 movw $610, record
body_610:
 fld1
 fldl neg
 .byte 0xd9,0xd0
end_610:
 call emit
skip_610:
.if !DOS
 cmpw $611, first_case
 ja skip_611
 cmpw $611, last_case
 jb skip_611
.endif
 fninit
 call clear_payload
 movw $611, record
body_611:
 fld1
 fldl neg
 .byte 0xd9,0xe0
end_611:
 call emit
skip_611:
.if !DOS
 cmpw $612, first_case
 ja skip_612
 cmpw $612, last_case
 jb skip_612
.endif
 fninit
 call clear_payload
 movw $612, record
body_612:
 fld1
 fldl neg
 .byte 0xd9,0xe1
end_612:
 call emit
skip_612:
.if !DOS
 cmpw $613, first_case
 ja skip_613
 cmpw $613, last_case
 jb skip_613
.endif
 fninit
 call clear_payload
 movw $613, record
body_613:
 fld1
 fldl neg
 .byte 0xd9,0xe4
end_613:
 call emit
skip_613:
.if !DOS
 cmpw $614, first_case
 ja skip_614
 cmpw $614, last_case
 jb skip_614
.endif
 fninit
 call clear_payload
 movw $614, record
body_614:
 fld1
 fldl neg
 .byte 0xd9,0xf6
end_614:
 call emit
skip_614:
.if !DOS
 cmpw $615, first_case
 ja skip_615
 cmpw $615, last_case
 jb skip_615
.endif
 fninit
 call clear_payload
 movw $615, record
body_615:
 fld1
 fldl neg
 .byte 0xd9,0xf7
end_615:
 call emit
skip_615:
.if !DOS
 cmpw $616, first_case
 ja skip_616
 cmpw $616, last_case
 jb skip_616
.endif
 fninit
 call clear_payload
 movw $616, record
body_616:
 fldt zero80
 fxam
end_616:
 call emit
skip_616:
.if !DOS
 cmpw $617, first_case
 ja skip_617
 cmpw $617, last_case
 jb skip_617
.endif
 fninit
 call clear_payload
 movw $617, record
body_617:
 fldt negzero80
 fxam
end_617:
 call emit
skip_617:
.if !DOS
 cmpw $618, first_case
 ja skip_618
 cmpw $618, last_case
 jb skip_618
.endif
 fninit
 call clear_payload
 movw $618, record
body_618:
 fldt tiny80
 fxam
end_618:
 call emit
skip_618:
.if !DOS
 cmpw $619, first_case
 ja skip_619
 cmpw $619, last_case
 jb skip_619
.endif
 fninit
 call clear_payload
 movw $619, record
body_619:
 fldt pden80
 fxam
end_619:
 call emit
skip_619:
.if !DOS
 cmpw $620, first_case
 ja skip_620
 cmpw $620, last_case
 jb skip_620
.endif
 fninit
 call clear_payload
 movw $620, record
body_620:
 fldt unnormal80
 fxam
end_620:
 call emit
skip_620:
.if !DOS
 cmpw $621, first_case
 ja skip_621
 cmpw $621, last_case
 jb skip_621
.endif
 fninit
 call clear_payload
 movw $621, record
body_621:
 fldt inf80
 fxam
end_621:
 call emit
skip_621:
.if !DOS
 cmpw $622, first_case
 ja skip_622
 cmpw $622, last_case
 jb skip_622
.endif
 fninit
 call clear_payload
 movw $622, record
body_622:
 fldt ninf80
 fxam
end_622:
 call emit
skip_622:
.if !DOS
 cmpw $623, first_case
 ja skip_623
 cmpw $623, last_case
 jb skip_623
.endif
 fninit
 call clear_payload
 movw $623, record
body_623:
 fldt qnan80
 fxam
end_623:
 call emit
skip_623:
.if !DOS
 cmpw $624, first_case
 ja skip_624
 cmpw $624, last_case
 jb skip_624
.endif
 fninit
 call clear_payload
 movw $624, record
body_624:
 fldt snan80
 fxam
end_624:
 call emit
skip_624:
.if !DOS
 cmpw $625, first_case
 ja skip_625
 cmpw $625, last_case
 jb skip_625
.endif
 fninit
 call clear_payload
 movw $625, record
body_625:
 fldt normal80
 fxam
end_625:
 call emit
skip_625:
.if !DOS
 cmpw $626, first_case
 ja skip_626
 cmpw $626, last_case
 jb skip_626
.endif
 fninit
 call clear_payload
 movw $626, record
body_626:
 fxam
end_626:
 call emit
skip_626:
.if !DOS
 cmpw $627, first_case
 ja skip_627
 cmpw $627, last_case
 jb skip_627
.endif
 fninit
 call clear_payload
 movw $627, record
body_627:
 fldcw cw_300
 .byte 0xd9,0xe8
end_627:
 call emit
skip_627:
.if !DOS
 cmpw $628, first_case
 ja skip_628
 cmpw $628, last_case
 jb skip_628
.endif
 fninit
 call clear_payload
 movw $628, record
body_628:
 fldcw cw_300
 .byte 0xd9,0xe9
end_628:
 call emit
skip_628:
.if !DOS
 cmpw $629, first_case
 ja skip_629
 cmpw $629, last_case
 jb skip_629
.endif
 fninit
 call clear_payload
 movw $629, record
body_629:
 fldcw cw_300
 .byte 0xd9,0xea
end_629:
 call emit
skip_629:
.if !DOS
 cmpw $630, first_case
 ja skip_630
 cmpw $630, last_case
 jb skip_630
.endif
 fninit
 call clear_payload
 movw $630, record
body_630:
 fldcw cw_300
 .byte 0xd9,0xeb
end_630:
 call emit
skip_630:
.if !DOS
 cmpw $631, first_case
 ja skip_631
 cmpw $631, last_case
 jb skip_631
.endif
 fninit
 call clear_payload
 movw $631, record
body_631:
 fldcw cw_300
 .byte 0xd9,0xec
end_631:
 call emit
skip_631:
.if !DOS
 cmpw $632, first_case
 ja skip_632
 cmpw $632, last_case
 jb skip_632
.endif
 fninit
 call clear_payload
 movw $632, record
body_632:
 fldcw cw_300
 .byte 0xd9,0xed
end_632:
 call emit
skip_632:
.if !DOS
 cmpw $633, first_case
 ja skip_633
 cmpw $633, last_case
 jb skip_633
.endif
 fninit
 call clear_payload
 movw $633, record
body_633:
 fldcw cw_300
 .byte 0xd9,0xee
end_633:
 call emit
skip_633:
.if !DOS
 cmpw $634, first_case
 ja skip_634
 cmpw $634, last_case
 jb skip_634
.endif
 fninit
 call clear_payload
 movw $634, record
body_634:
 fldcw cw_700
 .byte 0xd9,0xe8
end_634:
 call emit
skip_634:
.if !DOS
 cmpw $635, first_case
 ja skip_635
 cmpw $635, last_case
 jb skip_635
.endif
 fninit
 call clear_payload
 movw $635, record
body_635:
 fldcw cw_700
 .byte 0xd9,0xe9
end_635:
 call emit
skip_635:
.if !DOS
 cmpw $636, first_case
 ja skip_636
 cmpw $636, last_case
 jb skip_636
.endif
 fninit
 call clear_payload
 movw $636, record
body_636:
 fldcw cw_700
 .byte 0xd9,0xea
end_636:
 call emit
skip_636:
.if !DOS
 cmpw $637, first_case
 ja skip_637
 cmpw $637, last_case
 jb skip_637
.endif
 fninit
 call clear_payload
 movw $637, record
body_637:
 fldcw cw_700
 .byte 0xd9,0xeb
end_637:
 call emit
skip_637:
.if !DOS
 cmpw $638, first_case
 ja skip_638
 cmpw $638, last_case
 jb skip_638
.endif
 fninit
 call clear_payload
 movw $638, record
body_638:
 fldcw cw_700
 .byte 0xd9,0xec
end_638:
 call emit
skip_638:
.if !DOS
 cmpw $639, first_case
 ja skip_639
 cmpw $639, last_case
 jb skip_639
.endif
 fninit
 call clear_payload
 movw $639, record
body_639:
 fldcw cw_700
 .byte 0xd9,0xed
end_639:
 call emit
skip_639:
.if !DOS
 cmpw $640, first_case
 ja skip_640
 cmpw $640, last_case
 jb skip_640
.endif
 fninit
 call clear_payload
 movw $640, record
body_640:
 fldcw cw_700
 .byte 0xd9,0xee
end_640:
 call emit
skip_640:
.if !DOS
 cmpw $641, first_case
 ja skip_641
 cmpw $641, last_case
 jb skip_641
.endif
 fninit
 call clear_payload
 movw $641, record
body_641:
 fldcw cw_b00
 .byte 0xd9,0xe8
end_641:
 call emit
skip_641:
.if !DOS
 cmpw $642, first_case
 ja skip_642
 cmpw $642, last_case
 jb skip_642
.endif
 fninit
 call clear_payload
 movw $642, record
body_642:
 fldcw cw_b00
 .byte 0xd9,0xe9
end_642:
 call emit
skip_642:
.if !DOS
 cmpw $643, first_case
 ja skip_643
 cmpw $643, last_case
 jb skip_643
.endif
 fninit
 call clear_payload
 movw $643, record
body_643:
 fldcw cw_b00
 .byte 0xd9,0xea
end_643:
 call emit
skip_643:
.if !DOS
 cmpw $644, first_case
 ja skip_644
 cmpw $644, last_case
 jb skip_644
.endif
 fninit
 call clear_payload
 movw $644, record
body_644:
 fldcw cw_b00
 .byte 0xd9,0xeb
end_644:
 call emit
skip_644:
.if !DOS
 cmpw $645, first_case
 ja skip_645
 cmpw $645, last_case
 jb skip_645
.endif
 fninit
 call clear_payload
 movw $645, record
body_645:
 fldcw cw_b00
 .byte 0xd9,0xec
end_645:
 call emit
skip_645:
.if !DOS
 cmpw $646, first_case
 ja skip_646
 cmpw $646, last_case
 jb skip_646
.endif
 fninit
 call clear_payload
 movw $646, record
body_646:
 fldcw cw_b00
 .byte 0xd9,0xed
end_646:
 call emit
skip_646:
.if !DOS
 cmpw $647, first_case
 ja skip_647
 cmpw $647, last_case
 jb skip_647
.endif
 fninit
 call clear_payload
 movw $647, record
body_647:
 fldcw cw_b00
 .byte 0xd9,0xee
end_647:
 call emit
skip_647:
.if !DOS
 cmpw $648, first_case
 ja skip_648
 cmpw $648, last_case
 jb skip_648
.endif
 fninit
 call clear_payload
 movw $648, record
body_648:
 fldcw cw_f00
 .byte 0xd9,0xe8
end_648:
 call emit
skip_648:
.if !DOS
 cmpw $649, first_case
 ja skip_649
 cmpw $649, last_case
 jb skip_649
.endif
 fninit
 call clear_payload
 movw $649, record
body_649:
 fldcw cw_f00
 .byte 0xd9,0xe9
end_649:
 call emit
skip_649:
.if !DOS
 cmpw $650, first_case
 ja skip_650
 cmpw $650, last_case
 jb skip_650
.endif
 fninit
 call clear_payload
 movw $650, record
body_650:
 fldcw cw_f00
 .byte 0xd9,0xea
end_650:
 call emit
skip_650:
.if !DOS
 cmpw $651, first_case
 ja skip_651
 cmpw $651, last_case
 jb skip_651
.endif
 fninit
 call clear_payload
 movw $651, record
body_651:
 fldcw cw_f00
 .byte 0xd9,0xeb
end_651:
 call emit
skip_651:
.if !DOS
 cmpw $652, first_case
 ja skip_652
 cmpw $652, last_case
 jb skip_652
.endif
 fninit
 call clear_payload
 movw $652, record
body_652:
 fldcw cw_f00
 .byte 0xd9,0xec
end_652:
 call emit
skip_652:
.if !DOS
 cmpw $653, first_case
 ja skip_653
 cmpw $653, last_case
 jb skip_653
.endif
 fninit
 call clear_payload
 movw $653, record
body_653:
 fldcw cw_f00
 .byte 0xd9,0xed
end_653:
 call emit
skip_653:
.if !DOS
 cmpw $654, first_case
 ja skip_654
 cmpw $654, last_case
 jb skip_654
.endif
 fninit
 call clear_payload
 movw $654, record
body_654:
 fldcw cw_f00
 .byte 0xd9,0xee
end_654:
 call emit
skip_654:
.if !DOS
 cmpw $655, first_case
 ja skip_655
 cmpw $655, last_case
 jb skip_655
.endif
 fninit
 call clear_payload
 movw $655, record
body_655:
 fldt zero80
 fsqrt
end_655:
 call emit
skip_655:
.if !DOS
 cmpw $656, first_case
 ja skip_656
 cmpw $656, last_case
 jb skip_656
.endif
 fninit
 call clear_payload
 movw $656, record
body_656:
 fldt negzero80
 fsqrt
end_656:
 call emit
skip_656:
.if !DOS
 cmpw $657, first_case
 ja skip_657
 cmpw $657, last_case
 jb skip_657
.endif
 fninit
 call clear_payload
 movw $657, record
body_657:
 fldt normal80
 fsqrt
end_657:
 call emit
skip_657:
.if !DOS
 cmpw $658, first_case
 ja skip_658
 cmpw $658, last_case
 jb skip_658
.endif
 fninit
 call clear_payload
 movw $658, record
body_658:
 fldl neg
 fsqrt
end_658:
 call emit
skip_658:
.if !DOS
 cmpw $659, first_case
 ja skip_659
 cmpw $659, last_case
 jb skip_659
.endif
 fninit
 call clear_payload
 movw $659, record
body_659:
 fldt tiny80
 fsqrt
end_659:
 call emit
skip_659:
.if !DOS
 cmpw $660, first_case
 ja skip_660
 cmpw $660, last_case
 jb skip_660
.endif
 fninit
 call clear_payload
 movw $660, record
body_660:
 fldt inf80
 fsqrt
end_660:
 call emit
skip_660:
.if !DOS
 cmpw $661, first_case
 ja skip_661
 cmpw $661, last_case
 jb skip_661
.endif
 fninit
 call clear_payload
 movw $661, record
body_661:
 fldt qnan80
 fsqrt
end_661:
 call emit
skip_661:
.if !DOS
 cmpw $662, first_case
 ja skip_662
 cmpw $662, last_case
 jb skip_662
.endif
 fninit
 call clear_payload
 movw $662, record
body_662:
 fldt zero80
 frndint
end_662:
 call emit
skip_662:
.if !DOS
 cmpw $663, first_case
 ja skip_663
 cmpw $663, last_case
 jb skip_663
.endif
 fninit
 call clear_payload
 movw $663, record
body_663:
 fldt negzero80
 frndint
end_663:
 call emit
skip_663:
.if !DOS
 cmpw $664, first_case
 ja skip_664
 cmpw $664, last_case
 jb skip_664
.endif
 fninit
 call clear_payload
 movw $664, record
body_664:
 fldl double
 frndint
end_664:
 call emit
skip_664:
.if !DOS
 cmpw $665, first_case
 ja skip_665
 cmpw $665, last_case
 jb skip_665
.endif
 fninit
 call clear_payload
 movw $665, record
body_665:
 fldl neg
 frndint
end_665:
 call emit
skip_665:
.if !DOS
 cmpw $666, first_case
 ja skip_666
 cmpw $666, last_case
 jb skip_666
.endif
 fninit
 call clear_payload
 movw $666, record
body_666:
 fldl half
 frndint
end_666:
 call emit
skip_666:
.if !DOS
 cmpw $667, first_case
 ja skip_667
 cmpw $667, last_case
 jb skip_667
.endif
 fninit
 call clear_payload
 movw $667, record
body_667:
 fldt tiny80
 frndint
end_667:
 call emit
skip_667:
.if !DOS
 cmpw $668, first_case
 ja skip_668
 cmpw $668, last_case
 jb skip_668
.endif
 fninit
 call clear_payload
 movw $668, record
body_668:
 fldt inf80
 frndint
end_668:
 call emit
skip_668:
.if !DOS
 cmpw $669, first_case
 ja skip_669
 cmpw $669, last_case
 jb skip_669
.endif
 fninit
 call clear_payload
 movw $669, record
body_669:
 fldt qnan80
 frndint
end_669:
 call emit
skip_669:
.if !DOS
 cmpw $670, first_case
 ja skip_670
 cmpw $670, last_case
 jb skip_670
.endif
 fninit
 call clear_payload
 movw $670, record
body_670:
 fldt zero80
 fxtract
end_670:
 call emit
skip_670:
.if !DOS
 cmpw $671, first_case
 ja skip_671
 cmpw $671, last_case
 jb skip_671
.endif
 fninit
 call clear_payload
 movw $671, record
body_671:
 fldt negzero80
 fxtract
end_671:
 call emit
skip_671:
.if !DOS
 cmpw $672, first_case
 ja skip_672
 cmpw $672, last_case
 jb skip_672
.endif
 fninit
 call clear_payload
 movw $672, record
body_672:
 fldt normal80
 fxtract
end_672:
 call emit
skip_672:
.if !DOS
 cmpw $673, first_case
 ja skip_673
 cmpw $673, last_case
 jb skip_673
.endif
 fninit
 call clear_payload
 movw $673, record
body_673:
 fldt tiny80
 fxtract
end_673:
 call emit
skip_673:
.if !DOS
 cmpw $674, first_case
 ja skip_674
 cmpw $674, last_case
 jb skip_674
.endif
 fninit
 call clear_payload
 movw $674, record
body_674:
 fldt inf80
 fxtract
end_674:
 call emit
skip_674:
.if !DOS
 cmpw $675, first_case
 ja skip_675
 cmpw $675, last_case
 jb skip_675
.endif
 fninit
 call clear_payload
 movw $675, record
body_675:
 fldt qnan80
 fxtract
end_675:
 call emit
skip_675:
.if !DOS
 cmpw $676, first_case
 ja skip_676
 cmpw $676, last_case
 jb skip_676
.endif
 fninit
 call clear_payload
 movw $676, record
body_676:
 fldt zero80
 f2xm1
end_676:
 call emit
skip_676:
.if !DOS
 cmpw $677, first_case
 ja skip_677
 cmpw $677, last_case
 jb skip_677
.endif
 fninit
 call clear_payload
 movw $677, record
body_677:
 fldt negzero80
 f2xm1
end_677:
 call emit
skip_677:
.if !DOS
 cmpw $678, first_case
 ja skip_678
 cmpw $678, last_case
 jb skip_678
.endif
 fninit
 call clear_payload
 movw $678, record
body_678:
 fldl half
 f2xm1
end_678:
 call emit
skip_678:
.if !DOS
 cmpw $679, first_case
 ja skip_679
 cmpw $679, last_case
 jb skip_679
.endif
 fninit
 call clear_payload
 movw $679, record
body_679:
 fldl neg_half
 f2xm1
end_679:
 call emit
skip_679:
.if !DOS
 cmpw $680, first_case
 ja skip_680
 cmpw $680, last_case
 jb skip_680
.endif
 fninit
 call clear_payload
 movw $680, record
body_680:
 fldt qnan80
 f2xm1
end_680:
 call emit
skip_680:
.if !DOS
 cmpw $681, first_case
 ja skip_681
 cmpw $681, last_case
 jb skip_681
.endif
 fninit
 call clear_payload
 movw $681, record
body_681:
 fldt ninf80
 f2xm1
end_681:
 call emit
skip_681:
.if !DOS
 cmpw $682, first_case
 ja skip_682
 cmpw $682, last_case
 jb skip_682
.endif
 fninit
 call clear_payload
 movw $682, record
body_682:
 fldt zero80
 fsin
end_682:
 call emit
skip_682:
.if !DOS
 cmpw $683, first_case
 ja skip_683
 cmpw $683, last_case
 jb skip_683
.endif
 fninit
 call clear_payload
 movw $683, record
body_683:
 fldt negzero80
 fsin
end_683:
 call emit
skip_683:
.if !DOS
 cmpw $684, first_case
 ja skip_684
 cmpw $684, last_case
 jb skip_684
.endif
 fninit
 call clear_payload
 movw $684, record
body_684:
 fldl half
 fsin
end_684:
 call emit
skip_684:
.if !DOS
 cmpw $685, first_case
 ja skip_685
 cmpw $685, last_case
 jb skip_685
.endif
 fninit
 call clear_payload
 movw $685, record
body_685:
 fldt normal80
 fsin
end_685:
 call emit
skip_685:
.if !DOS
 cmpw $686, first_case
 ja skip_686
 cmpw $686, last_case
 jb skip_686
.endif
 fninit
 call clear_payload
 movw $686, record
body_686:
 fldt large80
 fsin
end_686:
 call emit
skip_686:
.if !DOS
 cmpw $687, first_case
 ja skip_687
 cmpw $687, last_case
 jb skip_687
.endif
 fninit
 call clear_payload
 movw $687, record
body_687:
 fldt range80
 fsin
end_687:
 call emit
skip_687:
.if !DOS
 cmpw $688, first_case
 ja skip_688
 cmpw $688, last_case
 jb skip_688
.endif
 fninit
 call clear_payload
 movw $688, record
body_688:
 fldt inf80
 fsin
end_688:
 call emit
skip_688:
.if !DOS
 cmpw $689, first_case
 ja skip_689
 cmpw $689, last_case
 jb skip_689
.endif
 fninit
 call clear_payload
 movw $689, record
body_689:
 fldt qnan80
 fsin
end_689:
 call emit
skip_689:
.if !DOS
 cmpw $690, first_case
 ja skip_690
 cmpw $690, last_case
 jb skip_690
.endif
 fninit
 call clear_payload
 movw $690, record
body_690:
 fldt zero80
 fcos
end_690:
 call emit
skip_690:
.if !DOS
 cmpw $691, first_case
 ja skip_691
 cmpw $691, last_case
 jb skip_691
.endif
 fninit
 call clear_payload
 movw $691, record
body_691:
 fldt negzero80
 fcos
end_691:
 call emit
skip_691:
.if !DOS
 cmpw $692, first_case
 ja skip_692
 cmpw $692, last_case
 jb skip_692
.endif
 fninit
 call clear_payload
 movw $692, record
body_692:
 fldl half
 fcos
end_692:
 call emit
skip_692:
.if !DOS
 cmpw $693, first_case
 ja skip_693
 cmpw $693, last_case
 jb skip_693
.endif
 fninit
 call clear_payload
 movw $693, record
body_693:
 fldt normal80
 fcos
end_693:
 call emit
skip_693:
.if !DOS
 cmpw $694, first_case
 ja skip_694
 cmpw $694, last_case
 jb skip_694
.endif
 fninit
 call clear_payload
 movw $694, record
body_694:
 fldt large80
 fcos
end_694:
 call emit
skip_694:
.if !DOS
 cmpw $695, first_case
 ja skip_695
 cmpw $695, last_case
 jb skip_695
.endif
 fninit
 call clear_payload
 movw $695, record
body_695:
 fldt range80
 fcos
end_695:
 call emit
skip_695:
.if !DOS
 cmpw $696, first_case
 ja skip_696
 cmpw $696, last_case
 jb skip_696
.endif
 fninit
 call clear_payload
 movw $696, record
body_696:
 fldt inf80
 fcos
end_696:
 call emit
skip_696:
.if !DOS
 cmpw $697, first_case
 ja skip_697
 cmpw $697, last_case
 jb skip_697
.endif
 fninit
 call clear_payload
 movw $697, record
body_697:
 fldt qnan80
 fcos
end_697:
 call emit
skip_697:
.if !DOS
 cmpw $698, first_case
 ja skip_698
 cmpw $698, last_case
 jb skip_698
.endif
 fninit
 call clear_payload
 movw $698, record
body_698:
 fldt zero80
 fptan
end_698:
 call emit
skip_698:
.if !DOS
 cmpw $699, first_case
 ja skip_699
 cmpw $699, last_case
 jb skip_699
.endif
 fninit
 call clear_payload
 movw $699, record
body_699:
 fldt negzero80
 fptan
end_699:
 call emit
skip_699:
.if !DOS
 cmpw $700, first_case
 ja skip_700
 cmpw $700, last_case
 jb skip_700
.endif
 fninit
 call clear_payload
 movw $700, record
body_700:
 fldl half
 fptan
end_700:
 call emit
skip_700:
.if !DOS
 cmpw $701, first_case
 ja skip_701
 cmpw $701, last_case
 jb skip_701
.endif
 fninit
 call clear_payload
 movw $701, record
body_701:
 fldt normal80
 fptan
end_701:
 call emit
skip_701:
.if !DOS
 cmpw $702, first_case
 ja skip_702
 cmpw $702, last_case
 jb skip_702
.endif
 fninit
 call clear_payload
 movw $702, record
body_702:
 fldt large80
 fptan
end_702:
 call emit
skip_702:
.if !DOS
 cmpw $703, first_case
 ja skip_703
 cmpw $703, last_case
 jb skip_703
.endif
 fninit
 call clear_payload
 movw $703, record
body_703:
 fldt range80
 fptan
end_703:
 call emit
skip_703:
.if !DOS
 cmpw $704, first_case
 ja skip_704
 cmpw $704, last_case
 jb skip_704
.endif
 fninit
 call clear_payload
 movw $704, record
body_704:
 fldt inf80
 fptan
end_704:
 call emit
skip_704:
.if !DOS
 cmpw $705, first_case
 ja skip_705
 cmpw $705, last_case
 jb skip_705
.endif
 fninit
 call clear_payload
 movw $705, record
body_705:
 fldt qnan80
 fptan
end_705:
 call emit
skip_705:
.if !DOS
 cmpw $706, first_case
 ja skip_706
 cmpw $706, last_case
 jb skip_706
.endif
 fninit
 call clear_payload
 movw $706, record
body_706:
 fldt zero80
 fsincos
end_706:
 call emit
skip_706:
.if !DOS
 cmpw $707, first_case
 ja skip_707
 cmpw $707, last_case
 jb skip_707
.endif
 fninit
 call clear_payload
 movw $707, record
body_707:
 fldt negzero80
 fsincos
end_707:
 call emit
skip_707:
.if !DOS
 cmpw $708, first_case
 ja skip_708
 cmpw $708, last_case
 jb skip_708
.endif
 fninit
 call clear_payload
 movw $708, record
body_708:
 fldl half
 fsincos
end_708:
 call emit
skip_708:
.if !DOS
 cmpw $709, first_case
 ja skip_709
 cmpw $709, last_case
 jb skip_709
.endif
 fninit
 call clear_payload
 movw $709, record
body_709:
 fldt normal80
 fsincos
end_709:
 call emit
skip_709:
.if !DOS
 cmpw $710, first_case
 ja skip_710
 cmpw $710, last_case
 jb skip_710
.endif
 fninit
 call clear_payload
 movw $710, record
body_710:
 fldt large80
 fsincos
end_710:
 call emit
skip_710:
.if !DOS
 cmpw $711, first_case
 ja skip_711
 cmpw $711, last_case
 jb skip_711
.endif
 fninit
 call clear_payload
 movw $711, record
body_711:
 fldt range80
 fsincos
end_711:
 call emit
skip_711:
.if !DOS
 cmpw $712, first_case
 ja skip_712
 cmpw $712, last_case
 jb skip_712
.endif
 fninit
 call clear_payload
 movw $712, record
body_712:
 fldt inf80
 fsincos
end_712:
 call emit
skip_712:
.if !DOS
 cmpw $713, first_case
 ja skip_713
 cmpw $713, last_case
 jb skip_713
.endif
 fninit
 call clear_payload
 movw $713, record
body_713:
 fldt qnan80
 fsincos
end_713:
 call emit
skip_713:
.if !DOS
 cmpw $714, first_case
 ja skip_714
 cmpw $714, last_case
 jb skip_714
.endif
 fninit
 call clear_payload
 movw $714, record
body_714:
 fldl three
 fldl half
 fpatan
end_714:
 call emit
skip_714:
.if !DOS
 cmpw $715, first_case
 ja skip_715
 cmpw $715, last_case
 jb skip_715
.endif
 fninit
 call clear_payload
 movw $715, record
body_715:
 fldl three
 fldl two
 fpatan
end_715:
 call emit
skip_715:
.if !DOS
 cmpw $716, first_case
 ja skip_716
 cmpw $716, last_case
 jb skip_716
.endif
 fninit
 call clear_payload
 movw $716, record
body_716:
 fldl three
 fldl neg_half
 fpatan
end_716:
 call emit
skip_716:
.if !DOS
 cmpw $717, first_case
 ja skip_717
 cmpw $717, last_case
 jb skip_717
.endif
 fninit
 call clear_payload
 movw $717, record
body_717:
 fldl three
 fldt zero80
 fpatan
end_717:
 call emit
skip_717:
.if !DOS
 cmpw $718, first_case
 ja skip_718
 cmpw $718, last_case
 jb skip_718
.endif
 fninit
 call clear_payload
 movw $718, record
body_718:
 fldl three
 fldt inf80
 fpatan
end_718:
 call emit
skip_718:
.if !DOS
 cmpw $719, first_case
 ja skip_719
 cmpw $719, last_case
 jb skip_719
.endif
 fninit
 call clear_payload
 movw $719, record
body_719:
 fldl three
 fldt qnan80
 fpatan
end_719:
 call emit
skip_719:
.if !DOS
 cmpw $720, first_case
 ja skip_720
 cmpw $720, last_case
 jb skip_720
.endif
 fninit
 call clear_payload
 movw $720, record
body_720:
 fldl three
 fldt large80
 fpatan
end_720:
 call emit
skip_720:
.if !DOS
 cmpw $721, first_case
 ja skip_721
 cmpw $721, last_case
 jb skip_721
.endif
 fninit
 call clear_payload
 movw $721, record
body_721:
 fldl three
 fldl half
 fyl2x
end_721:
 call emit
skip_721:
.if !DOS
 cmpw $722, first_case
 ja skip_722
 cmpw $722, last_case
 jb skip_722
.endif
 fninit
 call clear_payload
 movw $722, record
body_722:
 fldl three
 fldl two
 fyl2x
end_722:
 call emit
skip_722:
.if !DOS
 cmpw $723, first_case
 ja skip_723
 cmpw $723, last_case
 jb skip_723
.endif
 fninit
 call clear_payload
 movw $723, record
body_723:
 fldl three
 fldl neg_half
 fyl2x
end_723:
 call emit
skip_723:
.if !DOS
 cmpw $724, first_case
 ja skip_724
 cmpw $724, last_case
 jb skip_724
.endif
 fninit
 call clear_payload
 movw $724, record
body_724:
 fldl three
 fldt zero80
 fyl2x
end_724:
 call emit
skip_724:
.if !DOS
 cmpw $725, first_case
 ja skip_725
 cmpw $725, last_case
 jb skip_725
.endif
 fninit
 call clear_payload
 movw $725, record
body_725:
 fldl three
 fldt inf80
 fyl2x
end_725:
 call emit
skip_725:
.if !DOS
 cmpw $726, first_case
 ja skip_726
 cmpw $726, last_case
 jb skip_726
.endif
 fninit
 call clear_payload
 movw $726, record
body_726:
 fldl three
 fldt qnan80
 fyl2x
end_726:
 call emit
skip_726:
.if !DOS
 cmpw $727, first_case
 ja skip_727
 cmpw $727, last_case
 jb skip_727
.endif
 fninit
 call clear_payload
 movw $727, record
body_727:
 fldl three
 fldt large80
 fyl2x
end_727:
 call emit
skip_727:
.if !DOS
 cmpw $728, first_case
 ja skip_728
 cmpw $728, last_case
 jb skip_728
.endif
 fninit
 call clear_payload
 movw $728, record
body_728:
 fldl three
 fldl half
 fyl2xp1
end_728:
 call emit
skip_728:
.if !DOS
 cmpw $729, first_case
 ja skip_729
 cmpw $729, last_case
 jb skip_729
.endif
 fninit
 call clear_payload
 movw $729, record
body_729:
 fldl three
 fldl two
 fyl2xp1
end_729:
 call emit
skip_729:
.if !DOS
 cmpw $730, first_case
 ja skip_730
 cmpw $730, last_case
 jb skip_730
.endif
 fninit
 call clear_payload
 movw $730, record
body_730:
 fldl three
 fldl neg_half
 fyl2xp1
end_730:
 call emit
skip_730:
.if !DOS
 cmpw $731, first_case
 ja skip_731
 cmpw $731, last_case
 jb skip_731
.endif
 fninit
 call clear_payload
 movw $731, record
body_731:
 fldl three
 fldt zero80
 fyl2xp1
end_731:
 call emit
skip_731:
.if !DOS
 cmpw $732, first_case
 ja skip_732
 cmpw $732, last_case
 jb skip_732
.endif
 fninit
 call clear_payload
 movw $732, record
body_732:
 fldl three
 fldt inf80
 fyl2xp1
end_732:
 call emit
skip_732:
.if !DOS
 cmpw $733, first_case
 ja skip_733
 cmpw $733, last_case
 jb skip_733
.endif
 fninit
 call clear_payload
 movw $733, record
body_733:
 fldl three
 fldt qnan80
 fyl2xp1
end_733:
 call emit
skip_733:
.if !DOS
 cmpw $734, first_case
 ja skip_734
 cmpw $734, last_case
 jb skip_734
.endif
 fninit
 call clear_payload
 movw $734, record
body_734:
 fldl three
 fldt large80
 fyl2xp1
end_734:
 call emit
skip_734:
.if !DOS
 cmpw $735, first_case
 ja skip_735
 cmpw $735, last_case
 jb skip_735
.endif
 fninit
 call clear_payload
 movw $735, record
body_735:
 fldl three
 fldl half
 fscale
end_735:
 call emit
skip_735:
.if !DOS
 cmpw $736, first_case
 ja skip_736
 cmpw $736, last_case
 jb skip_736
.endif
 fninit
 call clear_payload
 movw $736, record
body_736:
 fldl three
 fldl two
 fscale
end_736:
 call emit
skip_736:
.if !DOS
 cmpw $737, first_case
 ja skip_737
 cmpw $737, last_case
 jb skip_737
.endif
 fninit
 call clear_payload
 movw $737, record
body_737:
 fldl three
 fldl neg_half
 fscale
end_737:
 call emit
skip_737:
.if !DOS
 cmpw $738, first_case
 ja skip_738
 cmpw $738, last_case
 jb skip_738
.endif
 fninit
 call clear_payload
 movw $738, record
body_738:
 fldl three
 fldt zero80
 fscale
end_738:
 call emit
skip_738:
.if !DOS
 cmpw $739, first_case
 ja skip_739
 cmpw $739, last_case
 jb skip_739
.endif
 fninit
 call clear_payload
 movw $739, record
body_739:
 fldl three
 fldt inf80
 fscale
end_739:
 call emit
skip_739:
.if !DOS
 cmpw $740, first_case
 ja skip_740
 cmpw $740, last_case
 jb skip_740
.endif
 fninit
 call clear_payload
 movw $740, record
body_740:
 fldl three
 fldt qnan80
 fscale
end_740:
 call emit
skip_740:
.if !DOS
 cmpw $741, first_case
 ja skip_741
 cmpw $741, last_case
 jb skip_741
.endif
 fninit
 call clear_payload
 movw $741, record
body_741:
 fldl three
 fldt large80
 fscale
end_741:
 call emit
skip_741:
.if !DOS
 cmpw $742, first_case
 ja skip_742
 cmpw $742, last_case
 jb skip_742
.endif
 fninit
 call clear_payload
 movw $742, record
body_742:
 fldl three
 fldl half
 fprem
end_742:
 call emit
skip_742:
.if !DOS
 cmpw $743, first_case
 ja skip_743
 cmpw $743, last_case
 jb skip_743
.endif
 fninit
 call clear_payload
 movw $743, record
body_743:
 fldl three
 fldl two
 fprem
end_743:
 call emit
skip_743:
.if !DOS
 cmpw $744, first_case
 ja skip_744
 cmpw $744, last_case
 jb skip_744
.endif
 fninit
 call clear_payload
 movw $744, record
body_744:
 fldl three
 fldl neg_half
 fprem
end_744:
 call emit
skip_744:
.if !DOS
 cmpw $745, first_case
 ja skip_745
 cmpw $745, last_case
 jb skip_745
.endif
 fninit
 call clear_payload
 movw $745, record
body_745:
 fldl three
 fldt zero80
 fprem
end_745:
 call emit
skip_745:
.if !DOS
 cmpw $746, first_case
 ja skip_746
 cmpw $746, last_case
 jb skip_746
.endif
 fninit
 call clear_payload
 movw $746, record
body_746:
 fldl three
 fldt inf80
 fprem
end_746:
 call emit
skip_746:
.if !DOS
 cmpw $747, first_case
 ja skip_747
 cmpw $747, last_case
 jb skip_747
.endif
 fninit
 call clear_payload
 movw $747, record
body_747:
 fldl three
 fldt qnan80
 fprem
end_747:
 call emit
skip_747:
.if !DOS
 cmpw $748, first_case
 ja skip_748
 cmpw $748, last_case
 jb skip_748
.endif
 fninit
 call clear_payload
 movw $748, record
body_748:
 fldl three
 fldt large80
 fprem
end_748:
 call emit
skip_748:
.if !DOS
 cmpw $749, first_case
 ja skip_749
 cmpw $749, last_case
 jb skip_749
.endif
 fninit
 call clear_payload
 movw $749, record
body_749:
 fldl three
 fldl half
 fprem1
end_749:
 call emit
skip_749:
.if !DOS
 cmpw $750, first_case
 ja skip_750
 cmpw $750, last_case
 jb skip_750
.endif
 fninit
 call clear_payload
 movw $750, record
body_750:
 fldl three
 fldl two
 fprem1
end_750:
 call emit
skip_750:
.if !DOS
 cmpw $751, first_case
 ja skip_751
 cmpw $751, last_case
 jb skip_751
.endif
 fninit
 call clear_payload
 movw $751, record
body_751:
 fldl three
 fldl neg_half
 fprem1
end_751:
 call emit
skip_751:
.if !DOS
 cmpw $752, first_case
 ja skip_752
 cmpw $752, last_case
 jb skip_752
.endif
 fninit
 call clear_payload
 movw $752, record
body_752:
 fldl three
 fldt zero80
 fprem1
end_752:
 call emit
skip_752:
.if !DOS
 cmpw $753, first_case
 ja skip_753
 cmpw $753, last_case
 jb skip_753
.endif
 fninit
 call clear_payload
 movw $753, record
body_753:
 fldl three
 fldt inf80
 fprem1
end_753:
 call emit
skip_753:
.if !DOS
 cmpw $754, first_case
 ja skip_754
 cmpw $754, last_case
 jb skip_754
.endif
 fninit
 call clear_payload
 movw $754, record
body_754:
 fldl three
 fldt qnan80
 fprem1
end_754:
 call emit
skip_754:
.if !DOS
 cmpw $755, first_case
 ja skip_755
 cmpw $755, last_case
 jb skip_755
.endif
 fninit
 call clear_payload
 movw $755, record
body_755:
 fldl three
 fldt large80
 fprem1
end_755:
 call emit
skip_755:
.if !DOS
 cmpw $756, first_case
 ja skip_756
 cmpw $756, last_case
 jb skip_756
.endif
 fninit
 call clear_payload
 movw $756, record
body_756:
 fldcw cw_000
 fldt normal80
 fsts payload
end_756:
 call emit
skip_756:
.if !DOS
 cmpw $757, first_case
 ja skip_757
 cmpw $757, last_case
 jb skip_757
.endif
 fninit
 call clear_payload
 movw $757, record
body_757:
 fldcw cw_000
 fldt normal80
 fstps payload
end_757:
 call emit
skip_757:
.if !DOS
 cmpw $758, first_case
 ja skip_758
 cmpw $758, last_case
 jb skip_758
.endif
 fninit
 call clear_payload
 movw $758, record
body_758:
 fldcw cw_000
 fldt normal80
 fstl payload
end_758:
 call emit
skip_758:
.if !DOS
 cmpw $759, first_case
 ja skip_759
 cmpw $759, last_case
 jb skip_759
.endif
 fninit
 call clear_payload
 movw $759, record
body_759:
 fldcw cw_000
 fldt normal80
 fstpl payload
end_759:
 call emit
skip_759:
.if !DOS
 cmpw $760, first_case
 ja skip_760
 cmpw $760, last_case
 jb skip_760
.endif
 fninit
 call clear_payload
 movw $760, record
body_760:
 fldcw cw_000
 fldt normal80
 fstpt payload
end_760:
 call emit
skip_760:
.if !DOS
 cmpw $761, first_case
 ja skip_761
 cmpw $761, last_case
 jb skip_761
.endif
 fninit
 call clear_payload
 movw $761, record
body_761:
 fldcw cw_000
 fldt normal80
 fists payload
end_761:
 call emit
skip_761:
.if !DOS
 cmpw $762, first_case
 ja skip_762
 cmpw $762, last_case
 jb skip_762
.endif
 fninit
 call clear_payload
 movw $762, record
body_762:
 fldcw cw_000
 fldt normal80
 fistps payload
end_762:
 call emit
skip_762:
.if !DOS
 cmpw $763, first_case
 ja skip_763
 cmpw $763, last_case
 jb skip_763
.endif
 fninit
 call clear_payload
 movw $763, record
body_763:
 fldcw cw_000
 fldt normal80
 fistl payload
end_763:
 call emit
skip_763:
.if !DOS
 cmpw $764, first_case
 ja skip_764
 cmpw $764, last_case
 jb skip_764
.endif
 fninit
 call clear_payload
 movw $764, record
body_764:
 fldcw cw_000
 fldt normal80
 fistpl payload
end_764:
 call emit
skip_764:
.if !DOS
 cmpw $765, first_case
 ja skip_765
 cmpw $765, last_case
 jb skip_765
.endif
 fninit
 call clear_payload
 movw $765, record
body_765:
 fldcw cw_000
 fldt normal80
 fistpq payload
end_765:
 call emit
skip_765:
.if !DOS
 cmpw $766, first_case
 ja skip_766
 cmpw $766, last_case
 jb skip_766
.endif
 fninit
 call clear_payload
 movw $766, record
body_766:
 fldcw cw_000
 fldt normal80
 fbstp payload
end_766:
 call emit
skip_766:
.if !DOS
 cmpw $767, first_case
 ja skip_767
 cmpw $767, last_case
 jb skip_767
.endif
 fninit
 call clear_payload
 movw $767, record
body_767:
 fldcw cw_400
 fldt normal80
 fsts payload
end_767:
 call emit
skip_767:
.if !DOS
 cmpw $768, first_case
 ja skip_768
 cmpw $768, last_case
 jb skip_768
.endif
 fninit
 call clear_payload
 movw $768, record
body_768:
 fldcw cw_400
 fldt normal80
 fstps payload
end_768:
 call emit
skip_768:
.if !DOS
 cmpw $769, first_case
 ja skip_769
 cmpw $769, last_case
 jb skip_769
.endif
 fninit
 call clear_payload
 movw $769, record
body_769:
 fldcw cw_400
 fldt normal80
 fstl payload
end_769:
 call emit
skip_769:
.if !DOS
 cmpw $770, first_case
 ja skip_770
 cmpw $770, last_case
 jb skip_770
.endif
 fninit
 call clear_payload
 movw $770, record
body_770:
 fldcw cw_400
 fldt normal80
 fstpl payload
end_770:
 call emit
skip_770:
.if !DOS
 cmpw $771, first_case
 ja skip_771
 cmpw $771, last_case
 jb skip_771
.endif
 fninit
 call clear_payload
 movw $771, record
body_771:
 fldcw cw_400
 fldt normal80
 fstpt payload
end_771:
 call emit
skip_771:
.if !DOS
 cmpw $772, first_case
 ja skip_772
 cmpw $772, last_case
 jb skip_772
.endif
 fninit
 call clear_payload
 movw $772, record
body_772:
 fldcw cw_400
 fldt normal80
 fists payload
end_772:
 call emit
skip_772:
.if !DOS
 cmpw $773, first_case
 ja skip_773
 cmpw $773, last_case
 jb skip_773
.endif
 fninit
 call clear_payload
 movw $773, record
body_773:
 fldcw cw_400
 fldt normal80
 fistps payload
end_773:
 call emit
skip_773:
.if !DOS
 cmpw $774, first_case
 ja skip_774
 cmpw $774, last_case
 jb skip_774
.endif
 fninit
 call clear_payload
 movw $774, record
body_774:
 fldcw cw_400
 fldt normal80
 fistl payload
end_774:
 call emit
skip_774:
.if !DOS
 cmpw $775, first_case
 ja skip_775
 cmpw $775, last_case
 jb skip_775
.endif
 fninit
 call clear_payload
 movw $775, record
body_775:
 fldcw cw_400
 fldt normal80
 fistpl payload
end_775:
 call emit
skip_775:
.if !DOS
 cmpw $776, first_case
 ja skip_776
 cmpw $776, last_case
 jb skip_776
.endif
 fninit
 call clear_payload
 movw $776, record
body_776:
 fldcw cw_400
 fldt normal80
 fistpq payload
end_776:
 call emit
skip_776:
.if !DOS
 cmpw $777, first_case
 ja skip_777
 cmpw $777, last_case
 jb skip_777
.endif
 fninit
 call clear_payload
 movw $777, record
body_777:
 fldcw cw_400
 fldt normal80
 fbstp payload
end_777:
 call emit
skip_777:
.if !DOS
 cmpw $778, first_case
 ja skip_778
 cmpw $778, last_case
 jb skip_778
.endif
 fninit
 call clear_payload
 movw $778, record
body_778:
 fldcw cw_800
 fldt normal80
 fsts payload
end_778:
 call emit
skip_778:
.if !DOS
 cmpw $779, first_case
 ja skip_779
 cmpw $779, last_case
 jb skip_779
.endif
 fninit
 call clear_payload
 movw $779, record
body_779:
 fldcw cw_800
 fldt normal80
 fstps payload
end_779:
 call emit
skip_779:
.if !DOS
 cmpw $780, first_case
 ja skip_780
 cmpw $780, last_case
 jb skip_780
.endif
 fninit
 call clear_payload
 movw $780, record
body_780:
 fldcw cw_800
 fldt normal80
 fstl payload
end_780:
 call emit
skip_780:
.if !DOS
 cmpw $781, first_case
 ja skip_781
 cmpw $781, last_case
 jb skip_781
.endif
 fninit
 call clear_payload
 movw $781, record
body_781:
 fldcw cw_800
 fldt normal80
 fstpl payload
end_781:
 call emit
skip_781:
.if !DOS
 cmpw $782, first_case
 ja skip_782
 cmpw $782, last_case
 jb skip_782
.endif
 fninit
 call clear_payload
 movw $782, record
body_782:
 fldcw cw_800
 fldt normal80
 fstpt payload
end_782:
 call emit
skip_782:
.if !DOS
 cmpw $783, first_case
 ja skip_783
 cmpw $783, last_case
 jb skip_783
.endif
 fninit
 call clear_payload
 movw $783, record
body_783:
 fldcw cw_800
 fldt normal80
 fists payload
end_783:
 call emit
skip_783:
.if !DOS
 cmpw $784, first_case
 ja skip_784
 cmpw $784, last_case
 jb skip_784
.endif
 fninit
 call clear_payload
 movw $784, record
body_784:
 fldcw cw_800
 fldt normal80
 fistps payload
end_784:
 call emit
skip_784:
.if !DOS
 cmpw $785, first_case
 ja skip_785
 cmpw $785, last_case
 jb skip_785
.endif
 fninit
 call clear_payload
 movw $785, record
body_785:
 fldcw cw_800
 fldt normal80
 fistl payload
end_785:
 call emit
skip_785:
.if !DOS
 cmpw $786, first_case
 ja skip_786
 cmpw $786, last_case
 jb skip_786
.endif
 fninit
 call clear_payload
 movw $786, record
body_786:
 fldcw cw_800
 fldt normal80
 fistpl payload
end_786:
 call emit
skip_786:
.if !DOS
 cmpw $787, first_case
 ja skip_787
 cmpw $787, last_case
 jb skip_787
.endif
 fninit
 call clear_payload
 movw $787, record
body_787:
 fldcw cw_800
 fldt normal80
 fistpq payload
end_787:
 call emit
skip_787:
.if !DOS
 cmpw $788, first_case
 ja skip_788
 cmpw $788, last_case
 jb skip_788
.endif
 fninit
 call clear_payload
 movw $788, record
body_788:
 fldcw cw_800
 fldt normal80
 fbstp payload
end_788:
 call emit
skip_788:
.if !DOS
 cmpw $789, first_case
 ja skip_789
 cmpw $789, last_case
 jb skip_789
.endif
 fninit
 call clear_payload
 movw $789, record
body_789:
 fldcw cw_c00
 fldt normal80
 fsts payload
end_789:
 call emit
skip_789:
.if !DOS
 cmpw $790, first_case
 ja skip_790
 cmpw $790, last_case
 jb skip_790
.endif
 fninit
 call clear_payload
 movw $790, record
body_790:
 fldcw cw_c00
 fldt normal80
 fstps payload
end_790:
 call emit
skip_790:
.if !DOS
 cmpw $791, first_case
 ja skip_791
 cmpw $791, last_case
 jb skip_791
.endif
 fninit
 call clear_payload
 movw $791, record
body_791:
 fldcw cw_c00
 fldt normal80
 fstl payload
end_791:
 call emit
skip_791:
.if !DOS
 cmpw $792, first_case
 ja skip_792
 cmpw $792, last_case
 jb skip_792
.endif
 fninit
 call clear_payload
 movw $792, record
body_792:
 fldcw cw_c00
 fldt normal80
 fstpl payload
end_792:
 call emit
skip_792:
.if !DOS
 cmpw $793, first_case
 ja skip_793
 cmpw $793, last_case
 jb skip_793
.endif
 fninit
 call clear_payload
 movw $793, record
body_793:
 fldcw cw_c00
 fldt normal80
 fstpt payload
end_793:
 call emit
skip_793:
.if !DOS
 cmpw $794, first_case
 ja skip_794
 cmpw $794, last_case
 jb skip_794
.endif
 fninit
 call clear_payload
 movw $794, record
body_794:
 fldcw cw_c00
 fldt normal80
 fists payload
end_794:
 call emit
skip_794:
.if !DOS
 cmpw $795, first_case
 ja skip_795
 cmpw $795, last_case
 jb skip_795
.endif
 fninit
 call clear_payload
 movw $795, record
body_795:
 fldcw cw_c00
 fldt normal80
 fistps payload
end_795:
 call emit
skip_795:
.if !DOS
 cmpw $796, first_case
 ja skip_796
 cmpw $796, last_case
 jb skip_796
.endif
 fninit
 call clear_payload
 movw $796, record
body_796:
 fldcw cw_c00
 fldt normal80
 fistl payload
end_796:
 call emit
skip_796:
.if !DOS
 cmpw $797, first_case
 ja skip_797
 cmpw $797, last_case
 jb skip_797
.endif
 fninit
 call clear_payload
 movw $797, record
body_797:
 fldcw cw_c00
 fldt normal80
 fistpl payload
end_797:
 call emit
skip_797:
.if !DOS
 cmpw $798, first_case
 ja skip_798
 cmpw $798, last_case
 jb skip_798
.endif
 fninit
 call clear_payload
 movw $798, record
body_798:
 fldcw cw_c00
 fldt normal80
 fistpq payload
end_798:
 call emit
skip_798:
.if !DOS
 cmpw $799, first_case
 ja skip_799
 cmpw $799, last_case
 jb skip_799
.endif
 fninit
 call clear_payload
 movw $799, record
body_799:
 fldcw cw_c00
 fldt normal80
 fbstp payload
end_799:
 call emit
skip_799:
.if !DOS
 cmpw $800, first_case
 ja skip_800
 cmpw $800, last_case
 jb skip_800
.endif
 fninit
 call clear_payload
 movw $800, record
body_800:
 fldcw cw_200
 fldt normal80
 fsts payload
end_800:
 call emit
skip_800:
.if !DOS
 cmpw $801, first_case
 ja skip_801
 cmpw $801, last_case
 jb skip_801
.endif
 fninit
 call clear_payload
 movw $801, record
body_801:
 fldcw cw_200
 fldt normal80
 fstps payload
end_801:
 call emit
skip_801:
.if !DOS
 cmpw $802, first_case
 ja skip_802
 cmpw $802, last_case
 jb skip_802
.endif
 fninit
 call clear_payload
 movw $802, record
body_802:
 fldcw cw_200
 fldt normal80
 fstl payload
end_802:
 call emit
skip_802:
.if !DOS
 cmpw $803, first_case
 ja skip_803
 cmpw $803, last_case
 jb skip_803
.endif
 fninit
 call clear_payload
 movw $803, record
body_803:
 fldcw cw_200
 fldt normal80
 fstpl payload
end_803:
 call emit
skip_803:
.if !DOS
 cmpw $804, first_case
 ja skip_804
 cmpw $804, last_case
 jb skip_804
.endif
 fninit
 call clear_payload
 movw $804, record
body_804:
 fldcw cw_200
 fldt normal80
 fstpt payload
end_804:
 call emit
skip_804:
.if !DOS
 cmpw $805, first_case
 ja skip_805
 cmpw $805, last_case
 jb skip_805
.endif
 fninit
 call clear_payload
 movw $805, record
body_805:
 fldcw cw_200
 fldt normal80
 fists payload
end_805:
 call emit
skip_805:
.if !DOS
 cmpw $806, first_case
 ja skip_806
 cmpw $806, last_case
 jb skip_806
.endif
 fninit
 call clear_payload
 movw $806, record
body_806:
 fldcw cw_200
 fldt normal80
 fistps payload
end_806:
 call emit
skip_806:
.if !DOS
 cmpw $807, first_case
 ja skip_807
 cmpw $807, last_case
 jb skip_807
.endif
 fninit
 call clear_payload
 movw $807, record
body_807:
 fldcw cw_200
 fldt normal80
 fistl payload
end_807:
 call emit
skip_807:
.if !DOS
 cmpw $808, first_case
 ja skip_808
 cmpw $808, last_case
 jb skip_808
.endif
 fninit
 call clear_payload
 movw $808, record
body_808:
 fldcw cw_200
 fldt normal80
 fistpl payload
end_808:
 call emit
skip_808:
.if !DOS
 cmpw $809, first_case
 ja skip_809
 cmpw $809, last_case
 jb skip_809
.endif
 fninit
 call clear_payload
 movw $809, record
body_809:
 fldcw cw_200
 fldt normal80
 fistpq payload
end_809:
 call emit
skip_809:
.if !DOS
 cmpw $810, first_case
 ja skip_810
 cmpw $810, last_case
 jb skip_810
.endif
 fninit
 call clear_payload
 movw $810, record
body_810:
 fldcw cw_200
 fldt normal80
 fbstp payload
end_810:
 call emit
skip_810:
.if !DOS
 cmpw $811, first_case
 ja skip_811
 cmpw $811, last_case
 jb skip_811
.endif
 fninit
 call clear_payload
 movw $811, record
body_811:
 fldcw cw_600
 fldt normal80
 fsts payload
end_811:
 call emit
skip_811:
.if !DOS
 cmpw $812, first_case
 ja skip_812
 cmpw $812, last_case
 jb skip_812
.endif
 fninit
 call clear_payload
 movw $812, record
body_812:
 fldcw cw_600
 fldt normal80
 fstps payload
end_812:
 call emit
skip_812:
.if !DOS
 cmpw $813, first_case
 ja skip_813
 cmpw $813, last_case
 jb skip_813
.endif
 fninit
 call clear_payload
 movw $813, record
body_813:
 fldcw cw_600
 fldt normal80
 fstl payload
end_813:
 call emit
skip_813:
.if !DOS
 cmpw $814, first_case
 ja skip_814
 cmpw $814, last_case
 jb skip_814
.endif
 fninit
 call clear_payload
 movw $814, record
body_814:
 fldcw cw_600
 fldt normal80
 fstpl payload
end_814:
 call emit
skip_814:
.if !DOS
 cmpw $815, first_case
 ja skip_815
 cmpw $815, last_case
 jb skip_815
.endif
 fninit
 call clear_payload
 movw $815, record
body_815:
 fldcw cw_600
 fldt normal80
 fstpt payload
end_815:
 call emit
skip_815:
.if !DOS
 cmpw $816, first_case
 ja skip_816
 cmpw $816, last_case
 jb skip_816
.endif
 fninit
 call clear_payload
 movw $816, record
body_816:
 fldcw cw_600
 fldt normal80
 fists payload
end_816:
 call emit
skip_816:
.if !DOS
 cmpw $817, first_case
 ja skip_817
 cmpw $817, last_case
 jb skip_817
.endif
 fninit
 call clear_payload
 movw $817, record
body_817:
 fldcw cw_600
 fldt normal80
 fistps payload
end_817:
 call emit
skip_817:
.if !DOS
 cmpw $818, first_case
 ja skip_818
 cmpw $818, last_case
 jb skip_818
.endif
 fninit
 call clear_payload
 movw $818, record
body_818:
 fldcw cw_600
 fldt normal80
 fistl payload
end_818:
 call emit
skip_818:
.if !DOS
 cmpw $819, first_case
 ja skip_819
 cmpw $819, last_case
 jb skip_819
.endif
 fninit
 call clear_payload
 movw $819, record
body_819:
 fldcw cw_600
 fldt normal80
 fistpl payload
end_819:
 call emit
skip_819:
.if !DOS
 cmpw $820, first_case
 ja skip_820
 cmpw $820, last_case
 jb skip_820
.endif
 fninit
 call clear_payload
 movw $820, record
body_820:
 fldcw cw_600
 fldt normal80
 fistpq payload
end_820:
 call emit
skip_820:
.if !DOS
 cmpw $821, first_case
 ja skip_821
 cmpw $821, last_case
 jb skip_821
.endif
 fninit
 call clear_payload
 movw $821, record
body_821:
 fldcw cw_600
 fldt normal80
 fbstp payload
end_821:
 call emit
skip_821:
.if !DOS
 cmpw $822, first_case
 ja skip_822
 cmpw $822, last_case
 jb skip_822
.endif
 fninit
 call clear_payload
 movw $822, record
body_822:
 fldcw cw_a00
 fldt normal80
 fsts payload
end_822:
 call emit
skip_822:
.if !DOS
 cmpw $823, first_case
 ja skip_823
 cmpw $823, last_case
 jb skip_823
.endif
 fninit
 call clear_payload
 movw $823, record
body_823:
 fldcw cw_a00
 fldt normal80
 fstps payload
end_823:
 call emit
skip_823:
.if !DOS
 cmpw $824, first_case
 ja skip_824
 cmpw $824, last_case
 jb skip_824
.endif
 fninit
 call clear_payload
 movw $824, record
body_824:
 fldcw cw_a00
 fldt normal80
 fstl payload
end_824:
 call emit
skip_824:
.if !DOS
 cmpw $825, first_case
 ja skip_825
 cmpw $825, last_case
 jb skip_825
.endif
 fninit
 call clear_payload
 movw $825, record
body_825:
 fldcw cw_a00
 fldt normal80
 fstpl payload
end_825:
 call emit
skip_825:
.if !DOS
 cmpw $826, first_case
 ja skip_826
 cmpw $826, last_case
 jb skip_826
.endif
 fninit
 call clear_payload
 movw $826, record
body_826:
 fldcw cw_a00
 fldt normal80
 fstpt payload
end_826:
 call emit
skip_826:
.if !DOS
 cmpw $827, first_case
 ja skip_827
 cmpw $827, last_case
 jb skip_827
.endif
 fninit
 call clear_payload
 movw $827, record
body_827:
 fldcw cw_a00
 fldt normal80
 fists payload
end_827:
 call emit
skip_827:
.if !DOS
 cmpw $828, first_case
 ja skip_828
 cmpw $828, last_case
 jb skip_828
.endif
 fninit
 call clear_payload
 movw $828, record
body_828:
 fldcw cw_a00
 fldt normal80
 fistps payload
end_828:
 call emit
skip_828:
.if !DOS
 cmpw $829, first_case
 ja skip_829
 cmpw $829, last_case
 jb skip_829
.endif
 fninit
 call clear_payload
 movw $829, record
body_829:
 fldcw cw_a00
 fldt normal80
 fistl payload
end_829:
 call emit
skip_829:
.if !DOS
 cmpw $830, first_case
 ja skip_830
 cmpw $830, last_case
 jb skip_830
.endif
 fninit
 call clear_payload
 movw $830, record
body_830:
 fldcw cw_a00
 fldt normal80
 fistpl payload
end_830:
 call emit
skip_830:
.if !DOS
 cmpw $831, first_case
 ja skip_831
 cmpw $831, last_case
 jb skip_831
.endif
 fninit
 call clear_payload
 movw $831, record
body_831:
 fldcw cw_a00
 fldt normal80
 fistpq payload
end_831:
 call emit
skip_831:
.if !DOS
 cmpw $832, first_case
 ja skip_832
 cmpw $832, last_case
 jb skip_832
.endif
 fninit
 call clear_payload
 movw $832, record
body_832:
 fldcw cw_a00
 fldt normal80
 fbstp payload
end_832:
 call emit
skip_832:
.if !DOS
 cmpw $833, first_case
 ja skip_833
 cmpw $833, last_case
 jb skip_833
.endif
 fninit
 call clear_payload
 movw $833, record
body_833:
 fldcw cw_e00
 fldt normal80
 fsts payload
end_833:
 call emit
skip_833:
.if !DOS
 cmpw $834, first_case
 ja skip_834
 cmpw $834, last_case
 jb skip_834
.endif
 fninit
 call clear_payload
 movw $834, record
body_834:
 fldcw cw_e00
 fldt normal80
 fstps payload
end_834:
 call emit
skip_834:
.if !DOS
 cmpw $835, first_case
 ja skip_835
 cmpw $835, last_case
 jb skip_835
.endif
 fninit
 call clear_payload
 movw $835, record
body_835:
 fldcw cw_e00
 fldt normal80
 fstl payload
end_835:
 call emit
skip_835:
.if !DOS
 cmpw $836, first_case
 ja skip_836
 cmpw $836, last_case
 jb skip_836
.endif
 fninit
 call clear_payload
 movw $836, record
body_836:
 fldcw cw_e00
 fldt normal80
 fstpl payload
end_836:
 call emit
skip_836:
.if !DOS
 cmpw $837, first_case
 ja skip_837
 cmpw $837, last_case
 jb skip_837
.endif
 fninit
 call clear_payload
 movw $837, record
body_837:
 fldcw cw_e00
 fldt normal80
 fstpt payload
end_837:
 call emit
skip_837:
.if !DOS
 cmpw $838, first_case
 ja skip_838
 cmpw $838, last_case
 jb skip_838
.endif
 fninit
 call clear_payload
 movw $838, record
body_838:
 fldcw cw_e00
 fldt normal80
 fists payload
end_838:
 call emit
skip_838:
.if !DOS
 cmpw $839, first_case
 ja skip_839
 cmpw $839, last_case
 jb skip_839
.endif
 fninit
 call clear_payload
 movw $839, record
body_839:
 fldcw cw_e00
 fldt normal80
 fistps payload
end_839:
 call emit
skip_839:
.if !DOS
 cmpw $840, first_case
 ja skip_840
 cmpw $840, last_case
 jb skip_840
.endif
 fninit
 call clear_payload
 movw $840, record
body_840:
 fldcw cw_e00
 fldt normal80
 fistl payload
end_840:
 call emit
skip_840:
.if !DOS
 cmpw $841, first_case
 ja skip_841
 cmpw $841, last_case
 jb skip_841
.endif
 fninit
 call clear_payload
 movw $841, record
body_841:
 fldcw cw_e00
 fldt normal80
 fistpl payload
end_841:
 call emit
skip_841:
.if !DOS
 cmpw $842, first_case
 ja skip_842
 cmpw $842, last_case
 jb skip_842
.endif
 fninit
 call clear_payload
 movw $842, record
body_842:
 fldcw cw_e00
 fldt normal80
 fistpq payload
end_842:
 call emit
skip_842:
.if !DOS
 cmpw $843, first_case
 ja skip_843
 cmpw $843, last_case
 jb skip_843
.endif
 fninit
 call clear_payload
 movw $843, record
body_843:
 fldcw cw_e00
 fldt normal80
 fbstp payload
end_843:
 call emit
skip_843:
.if !DOS
 cmpw $844, first_case
 ja skip_844
 cmpw $844, last_case
 jb skip_844
.endif
 fninit
 call clear_payload
 movw $844, record
body_844:
 fldcw cw_300
 fldt normal80
 fsts payload
end_844:
 call emit
skip_844:
.if !DOS
 cmpw $845, first_case
 ja skip_845
 cmpw $845, last_case
 jb skip_845
.endif
 fninit
 call clear_payload
 movw $845, record
body_845:
 fldcw cw_300
 fldt normal80
 fstps payload
end_845:
 call emit
skip_845:
.if !DOS
 cmpw $846, first_case
 ja skip_846
 cmpw $846, last_case
 jb skip_846
.endif
 fninit
 call clear_payload
 movw $846, record
body_846:
 fldcw cw_300
 fldt normal80
 fstl payload
end_846:
 call emit
skip_846:
.if !DOS
 cmpw $847, first_case
 ja skip_847
 cmpw $847, last_case
 jb skip_847
.endif
 fninit
 call clear_payload
 movw $847, record
body_847:
 fldcw cw_300
 fldt normal80
 fstpl payload
end_847:
 call emit
skip_847:
.if !DOS
 cmpw $848, first_case
 ja skip_848
 cmpw $848, last_case
 jb skip_848
.endif
 fninit
 call clear_payload
 movw $848, record
body_848:
 fldcw cw_300
 fldt normal80
 fstpt payload
end_848:
 call emit
skip_848:
.if !DOS
 cmpw $849, first_case
 ja skip_849
 cmpw $849, last_case
 jb skip_849
.endif
 fninit
 call clear_payload
 movw $849, record
body_849:
 fldcw cw_300
 fldt normal80
 fists payload
end_849:
 call emit
skip_849:
.if !DOS
 cmpw $850, first_case
 ja skip_850
 cmpw $850, last_case
 jb skip_850
.endif
 fninit
 call clear_payload
 movw $850, record
body_850:
 fldcw cw_300
 fldt normal80
 fistps payload
end_850:
 call emit
skip_850:
.if !DOS
 cmpw $851, first_case
 ja skip_851
 cmpw $851, last_case
 jb skip_851
.endif
 fninit
 call clear_payload
 movw $851, record
body_851:
 fldcw cw_300
 fldt normal80
 fistl payload
end_851:
 call emit
skip_851:
.if !DOS
 cmpw $852, first_case
 ja skip_852
 cmpw $852, last_case
 jb skip_852
.endif
 fninit
 call clear_payload
 movw $852, record
body_852:
 fldcw cw_300
 fldt normal80
 fistpl payload
end_852:
 call emit
skip_852:
.if !DOS
 cmpw $853, first_case
 ja skip_853
 cmpw $853, last_case
 jb skip_853
.endif
 fninit
 call clear_payload
 movw $853, record
body_853:
 fldcw cw_300
 fldt normal80
 fistpq payload
end_853:
 call emit
skip_853:
.if !DOS
 cmpw $854, first_case
 ja skip_854
 cmpw $854, last_case
 jb skip_854
.endif
 fninit
 call clear_payload
 movw $854, record
body_854:
 fldcw cw_300
 fldt normal80
 fbstp payload
end_854:
 call emit
skip_854:
.if !DOS
 cmpw $855, first_case
 ja skip_855
 cmpw $855, last_case
 jb skip_855
.endif
 fninit
 call clear_payload
 movw $855, record
body_855:
 fldcw cw_700
 fldt normal80
 fsts payload
end_855:
 call emit
skip_855:
.if !DOS
 cmpw $856, first_case
 ja skip_856
 cmpw $856, last_case
 jb skip_856
.endif
 fninit
 call clear_payload
 movw $856, record
body_856:
 fldcw cw_700
 fldt normal80
 fstps payload
end_856:
 call emit
skip_856:
.if !DOS
 cmpw $857, first_case
 ja skip_857
 cmpw $857, last_case
 jb skip_857
.endif
 fninit
 call clear_payload
 movw $857, record
body_857:
 fldcw cw_700
 fldt normal80
 fstl payload
end_857:
 call emit
skip_857:
.if !DOS
 cmpw $858, first_case
 ja skip_858
 cmpw $858, last_case
 jb skip_858
.endif
 fninit
 call clear_payload
 movw $858, record
body_858:
 fldcw cw_700
 fldt normal80
 fstpl payload
end_858:
 call emit
skip_858:
.if !DOS
 cmpw $859, first_case
 ja skip_859
 cmpw $859, last_case
 jb skip_859
.endif
 fninit
 call clear_payload
 movw $859, record
body_859:
 fldcw cw_700
 fldt normal80
 fstpt payload
end_859:
 call emit
skip_859:
.if !DOS
 cmpw $860, first_case
 ja skip_860
 cmpw $860, last_case
 jb skip_860
.endif
 fninit
 call clear_payload
 movw $860, record
body_860:
 fldcw cw_700
 fldt normal80
 fists payload
end_860:
 call emit
skip_860:
.if !DOS
 cmpw $861, first_case
 ja skip_861
 cmpw $861, last_case
 jb skip_861
.endif
 fninit
 call clear_payload
 movw $861, record
body_861:
 fldcw cw_700
 fldt normal80
 fistps payload
end_861:
 call emit
skip_861:
.if !DOS
 cmpw $862, first_case
 ja skip_862
 cmpw $862, last_case
 jb skip_862
.endif
 fninit
 call clear_payload
 movw $862, record
body_862:
 fldcw cw_700
 fldt normal80
 fistl payload
end_862:
 call emit
skip_862:
.if !DOS
 cmpw $863, first_case
 ja skip_863
 cmpw $863, last_case
 jb skip_863
.endif
 fninit
 call clear_payload
 movw $863, record
body_863:
 fldcw cw_700
 fldt normal80
 fistpl payload
end_863:
 call emit
skip_863:
.if !DOS
 cmpw $864, first_case
 ja skip_864
 cmpw $864, last_case
 jb skip_864
.endif
 fninit
 call clear_payload
 movw $864, record
body_864:
 fldcw cw_700
 fldt normal80
 fistpq payload
end_864:
 call emit
skip_864:
.if !DOS
 cmpw $865, first_case
 ja skip_865
 cmpw $865, last_case
 jb skip_865
.endif
 fninit
 call clear_payload
 movw $865, record
body_865:
 fldcw cw_700
 fldt normal80
 fbstp payload
end_865:
 call emit
skip_865:
.if !DOS
 cmpw $866, first_case
 ja skip_866
 cmpw $866, last_case
 jb skip_866
.endif
 fninit
 call clear_payload
 movw $866, record
body_866:
 fldcw cw_b00
 fldt normal80
 fsts payload
end_866:
 call emit
skip_866:
.if !DOS
 cmpw $867, first_case
 ja skip_867
 cmpw $867, last_case
 jb skip_867
.endif
 fninit
 call clear_payload
 movw $867, record
body_867:
 fldcw cw_b00
 fldt normal80
 fstps payload
end_867:
 call emit
skip_867:
.if !DOS
 cmpw $868, first_case
 ja skip_868
 cmpw $868, last_case
 jb skip_868
.endif
 fninit
 call clear_payload
 movw $868, record
body_868:
 fldcw cw_b00
 fldt normal80
 fstl payload
end_868:
 call emit
skip_868:
.if !DOS
 cmpw $869, first_case
 ja skip_869
 cmpw $869, last_case
 jb skip_869
.endif
 fninit
 call clear_payload
 movw $869, record
body_869:
 fldcw cw_b00
 fldt normal80
 fstpl payload
end_869:
 call emit
skip_869:
.if !DOS
 cmpw $870, first_case
 ja skip_870
 cmpw $870, last_case
 jb skip_870
.endif
 fninit
 call clear_payload
 movw $870, record
body_870:
 fldcw cw_b00
 fldt normal80
 fstpt payload
end_870:
 call emit
skip_870:
.if !DOS
 cmpw $871, first_case
 ja skip_871
 cmpw $871, last_case
 jb skip_871
.endif
 fninit
 call clear_payload
 movw $871, record
body_871:
 fldcw cw_b00
 fldt normal80
 fists payload
end_871:
 call emit
skip_871:
.if !DOS
 cmpw $872, first_case
 ja skip_872
 cmpw $872, last_case
 jb skip_872
.endif
 fninit
 call clear_payload
 movw $872, record
body_872:
 fldcw cw_b00
 fldt normal80
 fistps payload
end_872:
 call emit
skip_872:
.if !DOS
 cmpw $873, first_case
 ja skip_873
 cmpw $873, last_case
 jb skip_873
.endif
 fninit
 call clear_payload
 movw $873, record
body_873:
 fldcw cw_b00
 fldt normal80
 fistl payload
end_873:
 call emit
skip_873:
.if !DOS
 cmpw $874, first_case
 ja skip_874
 cmpw $874, last_case
 jb skip_874
.endif
 fninit
 call clear_payload
 movw $874, record
body_874:
 fldcw cw_b00
 fldt normal80
 fistpl payload
end_874:
 call emit
skip_874:
.if !DOS
 cmpw $875, first_case
 ja skip_875
 cmpw $875, last_case
 jb skip_875
.endif
 fninit
 call clear_payload
 movw $875, record
body_875:
 fldcw cw_b00
 fldt normal80
 fistpq payload
end_875:
 call emit
skip_875:
.if !DOS
 cmpw $876, first_case
 ja skip_876
 cmpw $876, last_case
 jb skip_876
.endif
 fninit
 call clear_payload
 movw $876, record
body_876:
 fldcw cw_b00
 fldt normal80
 fbstp payload
end_876:
 call emit
skip_876:
.if !DOS
 cmpw $877, first_case
 ja skip_877
 cmpw $877, last_case
 jb skip_877
.endif
 fninit
 call clear_payload
 movw $877, record
body_877:
 fldcw cw_f00
 fldt normal80
 fsts payload
end_877:
 call emit
skip_877:
.if !DOS
 cmpw $878, first_case
 ja skip_878
 cmpw $878, last_case
 jb skip_878
.endif
 fninit
 call clear_payload
 movw $878, record
body_878:
 fldcw cw_f00
 fldt normal80
 fstps payload
end_878:
 call emit
skip_878:
.if !DOS
 cmpw $879, first_case
 ja skip_879
 cmpw $879, last_case
 jb skip_879
.endif
 fninit
 call clear_payload
 movw $879, record
body_879:
 fldcw cw_f00
 fldt normal80
 fstl payload
end_879:
 call emit
skip_879:
.if !DOS
 cmpw $880, first_case
 ja skip_880
 cmpw $880, last_case
 jb skip_880
.endif
 fninit
 call clear_payload
 movw $880, record
body_880:
 fldcw cw_f00
 fldt normal80
 fstpl payload
end_880:
 call emit
skip_880:
.if !DOS
 cmpw $881, first_case
 ja skip_881
 cmpw $881, last_case
 jb skip_881
.endif
 fninit
 call clear_payload
 movw $881, record
body_881:
 fldcw cw_f00
 fldt normal80
 fstpt payload
end_881:
 call emit
skip_881:
.if !DOS
 cmpw $882, first_case
 ja skip_882
 cmpw $882, last_case
 jb skip_882
.endif
 fninit
 call clear_payload
 movw $882, record
body_882:
 fldcw cw_f00
 fldt normal80
 fists payload
end_882:
 call emit
skip_882:
.if !DOS
 cmpw $883, first_case
 ja skip_883
 cmpw $883, last_case
 jb skip_883
.endif
 fninit
 call clear_payload
 movw $883, record
body_883:
 fldcw cw_f00
 fldt normal80
 fistps payload
end_883:
 call emit
skip_883:
.if !DOS
 cmpw $884, first_case
 ja skip_884
 cmpw $884, last_case
 jb skip_884
.endif
 fninit
 call clear_payload
 movw $884, record
body_884:
 fldcw cw_f00
 fldt normal80
 fistl payload
end_884:
 call emit
skip_884:
.if !DOS
 cmpw $885, first_case
 ja skip_885
 cmpw $885, last_case
 jb skip_885
.endif
 fninit
 call clear_payload
 movw $885, record
body_885:
 fldcw cw_f00
 fldt normal80
 fistpl payload
end_885:
 call emit
skip_885:
.if !DOS
 cmpw $886, first_case
 ja skip_886
 cmpw $886, last_case
 jb skip_886
.endif
 fninit
 call clear_payload
 movw $886, record
body_886:
 fldcw cw_f00
 fldt normal80
 fistpq payload
end_886:
 call emit
skip_886:
.if !DOS
 cmpw $887, first_case
 ja skip_887
 cmpw $887, last_case
 jb skip_887
.endif
 fninit
 call clear_payload
 movw $887, record
body_887:
 fldcw cw_f00
 fldt normal80
 fbstp payload
end_887:
 call emit
skip_887:
.if !DOS
 cmpw $888, first_case
 ja skip_888
 cmpw $888, last_case
 jb skip_888
.endif
 fninit
 call clear_payload
 movw $888, record
body_888:
 flds single
end_888:
 call emit
skip_888:
.if !DOS
 cmpw $889, first_case
 ja skip_889
 cmpw $889, last_case
 jb skip_889
.endif
 fninit
 call clear_payload
 movw $889, record
body_889:
 fldl double
end_889:
 call emit
skip_889:
.if !DOS
 cmpw $890, first_case
 ja skip_890
 cmpw $890, last_case
 jb skip_890
.endif
 fninit
 call clear_payload
 movw $890, record
body_890:
 fldt normal80
end_890:
 call emit
skip_890:
.if !DOS
 cmpw $891, first_case
 ja skip_891
 cmpw $891, last_case
 jb skip_891
.endif
 fninit
 call clear_payload
 movw $891, record
body_891:
 filds int16
end_891:
 call emit
skip_891:
.if !DOS
 cmpw $892, first_case
 ja skip_892
 cmpw $892, last_case
 jb skip_892
.endif
 fninit
 call clear_payload
 movw $892, record
body_892:
 fildl int32
end_892:
 call emit
skip_892:
.if !DOS
 cmpw $893, first_case
 ja skip_893
 cmpw $893, last_case
 jb skip_893
.endif
 fninit
 call clear_payload
 movw $893, record
body_893:
 fildq int64
end_893:
 call emit
skip_893:
.if !DOS
 cmpw $894, first_case
 ja skip_894
 cmpw $894, last_case
 jb skip_894
.endif
 fninit
 call clear_payload
 movw $894, record
body_894:
 fbld bcd
end_894:
 call emit
skip_894:
.if !DOS
 cmpw $895, first_case
 ja skip_895
 cmpw $895, last_case
 jb skip_895
.endif
 fninit
 call clear_payload
 movw $895, record
body_895:
 fldt inf80
 fistps payload
end_895:
 call emit
skip_895:
.if !DOS
 cmpw $896, first_case
 ja skip_896
 cmpw $896, last_case
 jb skip_896
.endif
 fninit
 call clear_payload
 movw $896, record
body_896:
 fldt qnan80
 fistps payload
end_896:
 call emit
skip_896:
.if !DOS
 cmpw $897, first_case
 ja skip_897
 cmpw $897, last_case
 jb skip_897
.endif
 fninit
 call clear_payload
 movw $897, record
body_897:
 fldt tiny80
 fistps payload
end_897:
 call emit
skip_897:
.if !DOS
 cmpw $898, first_case
 ja skip_898
 cmpw $898, last_case
 jb skip_898
.endif
 fninit
 call clear_payload
 movw $898, record
body_898:
 fldt large80
 fistps payload
end_898:
 call emit
skip_898:
.if !DOS
 cmpw $899, first_case
 ja skip_899
 cmpw $899, last_case
 jb skip_899
.endif
 fninit
 call clear_payload
 movw $899, record
body_899:
 fldt inf80
 fistpl payload
end_899:
 call emit
skip_899:
.if !DOS
 cmpw $900, first_case
 ja skip_900
 cmpw $900, last_case
 jb skip_900
.endif
 fninit
 call clear_payload
 movw $900, record
body_900:
 fldt qnan80
 fistpl payload
end_900:
 call emit
skip_900:
.if !DOS
 cmpw $901, first_case
 ja skip_901
 cmpw $901, last_case
 jb skip_901
.endif
 fninit
 call clear_payload
 movw $901, record
body_901:
 fldt tiny80
 fistpl payload
end_901:
 call emit
skip_901:
.if !DOS
 cmpw $902, first_case
 ja skip_902
 cmpw $902, last_case
 jb skip_902
.endif
 fninit
 call clear_payload
 movw $902, record
body_902:
 fldt large80
 fistpl payload
end_902:
 call emit
skip_902:
.if !DOS
 cmpw $903, first_case
 ja skip_903
 cmpw $903, last_case
 jb skip_903
.endif
 fninit
 call clear_payload
 movw $903, record
body_903:
 fldt inf80
 fistpq payload
end_903:
 call emit
skip_903:
.if !DOS
 cmpw $904, first_case
 ja skip_904
 cmpw $904, last_case
 jb skip_904
.endif
 fninit
 call clear_payload
 movw $904, record
body_904:
 fldt qnan80
 fistpq payload
end_904:
 call emit
skip_904:
.if !DOS
 cmpw $905, first_case
 ja skip_905
 cmpw $905, last_case
 jb skip_905
.endif
 fninit
 call clear_payload
 movw $905, record
body_905:
 fldt tiny80
 fistpq payload
end_905:
 call emit
skip_905:
.if !DOS
 cmpw $906, first_case
 ja skip_906
 cmpw $906, last_case
 jb skip_906
.endif
 fninit
 call clear_payload
 movw $906, record
body_906:
 fldt large80
 fistpq payload
end_906:
 call emit
skip_906:
.if !DOS
 cmpw $907, first_case
 ja skip_907
 cmpw $907, last_case
 jb skip_907
.endif
 fninit
 call clear_payload
 movw $907, record
body_907:
 fldt inf80
 fbstp payload
end_907:
 call emit
skip_907:
.if !DOS
 cmpw $908, first_case
 ja skip_908
 cmpw $908, last_case
 jb skip_908
.endif
 fninit
 call clear_payload
 movw $908, record
body_908:
 fldt qnan80
 fbstp payload
end_908:
 call emit
skip_908:
.if !DOS
 cmpw $909, first_case
 ja skip_909
 cmpw $909, last_case
 jb skip_909
.endif
 fninit
 call clear_payload
 movw $909, record
body_909:
 fldt tiny80
 fbstp payload
end_909:
 call emit
skip_909:
.if !DOS
 cmpw $910, first_case
 ja skip_910
 cmpw $910, last_case
 jb skip_910
.endif
 fninit
 call clear_payload
 movw $910, record
body_910:
 fldt large80
 fbstp payload
end_910:
 call emit
skip_910:
.if !DOS
 cmpw $911, first_case
 ja skip_911
 cmpw $911, last_case
 jb skip_911
.endif
 fninit
 call clear_payload
 movw $911, record
body_911:
 fldt inf80
 fstps payload
end_911:
 call emit
skip_911:
.if !DOS
 cmpw $912, first_case
 ja skip_912
 cmpw $912, last_case
 jb skip_912
.endif
 fninit
 call clear_payload
 movw $912, record
body_912:
 fldt qnan80
 fstps payload
end_912:
 call emit
skip_912:
.if !DOS
 cmpw $913, first_case
 ja skip_913
 cmpw $913, last_case
 jb skip_913
.endif
 fninit
 call clear_payload
 movw $913, record
body_913:
 fldt tiny80
 fstps payload
end_913:
 call emit
skip_913:
.if !DOS
 cmpw $914, first_case
 ja skip_914
 cmpw $914, last_case
 jb skip_914
.endif
 fninit
 call clear_payload
 movw $914, record
body_914:
 fldt large80
 fstps payload
end_914:
 call emit
skip_914:
.if !DOS
 cmpw $915, first_case
 ja skip_915
 cmpw $915, last_case
 jb skip_915
.endif
 fninit
 call clear_payload
 movw $915, record
body_915:
 fldt inf80
 fstpl payload
end_915:
 call emit
skip_915:
.if !DOS
 cmpw $916, first_case
 ja skip_916
 cmpw $916, last_case
 jb skip_916
.endif
 fninit
 call clear_payload
 movw $916, record
body_916:
 fldt qnan80
 fstpl payload
end_916:
 call emit
skip_916:
.if !DOS
 cmpw $917, first_case
 ja skip_917
 cmpw $917, last_case
 jb skip_917
.endif
 fninit
 call clear_payload
 movw $917, record
body_917:
 fldt tiny80
 fstpl payload
end_917:
 call emit
skip_917:
.if !DOS
 cmpw $918, first_case
 ja skip_918
 cmpw $918, last_case
 jb skip_918
.endif
 fninit
 call clear_payload
 movw $918, record
body_918:
 fldt large80
 fstpl payload
end_918:
 call emit
skip_918:
.if !DOS
 cmpw $919, first_case
 ja skip_919
 cmpw $919, last_case
 jb skip_919
.endif
 fninit
 call clear_payload
 movw $919, record
body_919:
 fldcw cw_b00
 fld1
 fldz
 fnstenvs payload
end_919:
 call emit
skip_919:
.if !DOS
 cmpw $920, first_case
 ja skip_920
 cmpw $920, last_case
 jb skip_920
.endif
 fninit
 call clear_payload
 movw $920, record
body_920:
 fldcw cw_b00
 fld1
 fldz
 fnstenvs payload
 fld1
 fldenvs payload
end_920:
 call emit
skip_920:
.if !DOS
 cmpw $921, first_case
 ja skip_921
 cmpw $921, last_case
 jb skip_921
.endif
 fninit
 call clear_payload
 movw $921, record
body_921:
 fldcw cw_b00
 fld1
 fldz
 fnsaves payload
end_921:
 call emit
skip_921:
.if !DOS
 cmpw $922, first_case
 ja skip_922
 cmpw $922, last_case
 jb skip_922
.endif
 fninit
 call clear_payload
 movw $922, record
body_922:
 fldcw cw_b00
 fld1
 fldz
 fnsaves payload
 fldl neg
 frstors payload
end_922:
 call emit
skip_922:
.if !DOS
 cmpw $923, first_case
 ja skip_923
 cmpw $923, last_case
 jb skip_923
.endif
 fninit
 call clear_payload
 movw $923, record
body_923:
 fldcw cw_b00
 fld1
 fldz
 fnstenvl payload
end_923:
 call emit
skip_923:
.if !DOS
 cmpw $924, first_case
 ja skip_924
 cmpw $924, last_case
 jb skip_924
.endif
 fninit
 call clear_payload
 movw $924, record
body_924:
 fldcw cw_b00
 fld1
 fldz
 fnstenvl payload
 fld1
 fldenvl payload
end_924:
 call emit
skip_924:
.if !DOS
 cmpw $925, first_case
 ja skip_925
 cmpw $925, last_case
 jb skip_925
.endif
 fninit
 call clear_payload
 movw $925, record
body_925:
 fldcw cw_b00
 fld1
 fldz
 fnsavel payload
end_925:
 call emit
skip_925:
.if !DOS
 cmpw $926, first_case
 ja skip_926
 cmpw $926, last_case
 jb skip_926
.endif
 fninit
 call clear_payload
 movw $926, record
body_926:
 fldcw cw_b00
 fld1
 fldz
 fnsavel payload
 fldl neg
 frstorl payload
end_926:
 call emit
skip_926:
.if !DOS
 cmpw $927, first_case
 ja skip_927
 cmpw $927, last_case
 jb skip_927
.endif
 fninit
 call clear_payload
 movw $927, record
body_927:
 fldcw cw_b00
 fnstcw payload
end_927:
 call emit
skip_927:
.if !DOS
 cmpw $928, first_case
 ja skip_928
 cmpw $928, last_case
 jb skip_928
.endif
 fninit
 call clear_payload
 movw $928, record
body_928:
 fld1
 fldz
 fnstsw payload
end_928:
 call emit
skip_928:
.if !DOS
 cmpw $929, first_case
 ja skip_929
 cmpw $929, last_case
 jb skip_929
.endif
 fninit
 call clear_payload
 movw $929, record
body_929:
 fld1
 fldz
 fnstsw %ax
 movw %ax,payload
end_929:
 call emit
skip_929:
.if !DOS
 cmpw $930, first_case
 ja skip_930
 cmpw $930, last_case
 jb skip_930
.endif
 fninit
 call clear_payload
 movw $930, record
body_930:
 fldz
 fldz
 fdivp %st,%st(1)
 fnclex
end_930:
 call emit
skip_930:
.if !DOS
 cmpw $931, first_case
 ja skip_931
 cmpw $931, last_case
 jb skip_931
.endif
 fninit
 call clear_payload
 movw $931, record
body_931:
 fldcw cw_b00
 fld1
 fldz
 fninit
end_931:
 call emit
skip_931:
.if !DOS
 cmpw $932, first_case
 ja skip_932
 cmpw $932, last_case
 jb skip_932
.endif
 fninit
 call clear_payload
 movw $932, record
body_932:
 fld1
 fwait
end_932:
 call emit
skip_932:
.if !DOS
 cmpw $933, first_case
 ja skip_933
 cmpw $933, last_case
 jb skip_933
.endif
 fninit
 call clear_payload
 movw $933, record
body_933:
 fadd %st(1),%st
end_933:
 call emit
skip_933:
.if !DOS
 cmpw $934, first_case
 ja skip_934
 cmpw $934, last_case
 jb skip_934
.endif
 fninit
 call clear_payload
 movw $934, record
body_934:
 fldl two
 fldl three
 fldl half
 fldl neg
 fldz
 fld1
 fldl double_a
 fldl double
 fld1
end_934:
 call emit
skip_934:
