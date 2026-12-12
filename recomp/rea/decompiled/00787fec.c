// 00787fec FUN_00787fec [[00787fec, 00788070]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint FUN_00787fec(void)

{
  int iVar1;
  int *piVar2;
  uint uVar3;
  undefined4 *puVar4;
  undefined4 uVar5;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x1c);
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e36fb0);
  iVar1 = *_DAT_011df160;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  piVar2 = (int *)(**(code **)(iVar1 + 0x48))(unaff_EBP + -0x28);
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  uVar3 = __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  if (piVar2 == (int *)0x0) {
    uVar3 = uVar3 & 0xffffff00;
  }
  else {
    puVar4 = (undefined4 *)FUN_0040329c(0xc);
    if (puVar4 == (undefined4 *)0x0) {
      puVar4 = (undefined4 *)0x0;
    }
    else {
      puVar4[1] = 0;
      *puVar4 = &UNK_00e39510;
      puVar4[2] = extraout_ECX;
      extraout_ECX[0x19] = 1;
    }
    iVar1 = *piVar2;
    uVar5 = (**(code **)(*extraout_ECX + 0xc))(0,puVar4);
    uVar3 = (**(code **)(iVar1 + 0xcc))(uVar5);
  }
  return uVar3;
}


