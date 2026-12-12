// 00835888 FUN_00835888 [[00835888, 008358f0]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

undefined4 * FUN_00835888(void)

{
  char cVar1;
  int iVar2;
  undefined4 *puVar3;
  int unaff_EBP;
  undefined1 auStack_24 [24];
  undefined4 uStack_c;
  undefined4 uStack_8;
  undefined4 uStack_4;
  
  uStack_4 = 4;
  uStack_8 = 0x835894;
  FUN_008adf27();
  uStack_8 = 100;
  uStack_c = 0x83589b;
  iVar2 = FUN_0040329c();
  *(int *)(unaff_EBP + -0x10) = iVar2;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  if (iVar2 == 0) {
    puVar3 = (undefined4 *)0x0;
  }
  else {
    uStack_8 = 0x8358ae;
    puVar3 = (undefined4 *)FUN_00831423();
  }
  uStack_8 = *(undefined4 *)(unaff_EBP + 0xc);
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  *(undefined1 **)(unaff_EBP + 0xc) = auStack_24;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_ABV01__Z
            (*(undefined4 *)(unaff_EBP + 8));
  cVar1 = FUN_0083186d();
  if (cVar1 == '\0') {
    if (puVar3 != (undefined4 *)0x0) {
      (**(code **)*puVar3)(1);
    }
    puVar3 = (undefined4 *)0x0;
  }
  return puVar3;
}


