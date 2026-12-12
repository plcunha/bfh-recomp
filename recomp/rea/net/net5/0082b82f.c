// 0082b82f FUN_0082b82f [[0082b82f, 0082b9e2]]

void FUN_0082b82f(void)

{
  uint uVar1;
  int iVar2;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf90(0x84);
  iVar2 = *(int *)(unaff_EBP + 0xc);
  uVar1 = *(uint *)(iVar2 + 0x18);
  *(undefined4 *)(unaff_EBP + -0x54) = *(undefined4 *)(unaff_EBP + 0x10);
  if (uVar1 < 0x10) {
    iVar2 = iVar2 + 4;
  }
  else {
    iVar2 = *(int *)(iVar2 + 4);
  }
  strncpy_s(unaff_EBP + -0x50,0x20,iVar2,0x20);
  iVar2 = *(int *)(unaff_EBP + -0x54);
  if (*(uint *)(iVar2 + 0x18) < 0x10) {
    iVar2 = iVar2 + 4;
  }
  else {
    iVar2 = *(int *)(iVar2 + 4);
  }
  strncpy_s(unaff_EBP + -0x58,4,iVar2,4);
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e6b714);
  *(undefined4 *)(unaff_EBP + -4) = 0;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e6b724);
  iVar2 = *DAT_011df15c;
  *(undefined1 *)(unaff_EBP + -4) = 1;
  iVar2 = (**(code **)(iVar2 + 0x40))(unaff_EBP + -0x74,unaff_EBP + -0x90);
  if (*(uint *)(iVar2 + 0x18) < 0x10) {
    iVar2 = iVar2 + 4;
  }
  else {
    iVar2 = *(int *)(iVar2 + 4);
  }
  strncpy_s(unaff_EBP + -0x30,0x20,iVar2,0x20);
  *(undefined1 *)(unaff_EBP + -4) = 0;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  FUN_0081408c(*(undefined4 *)(extraout_ECX + 0xf8),0x5c1);
  FUN_0081401c(0);
  FUN_0084924a(1);
  *(undefined4 *)(unaff_EBP + -0x54) = 0x1002;
  FUN_00813f05(unaff_EBP + -0x54,0x20);
  *(undefined4 *)(unaff_EBP + -0x54) = *(undefined4 *)(extraout_ECX + 0xa8);
  FUN_00813f05(unaff_EBP + -0x54,0x20);
  FUN_00813f05(unaff_EBP + 8,1);
  FUN_00813f05(unaff_EBP + -0x58,0x20);
  FUN_00813f05(unaff_EBP + -0x50,0x100);
  FUN_00813f05(unaff_EBP + -0x30,0x100);
  uVar1 = (*(undefined4 **)(extraout_ECX + 0x100))[6];
  (**(code **)(**(int **)(extraout_ECX + 0xd8) + 8))
            (**(undefined4 **)(extraout_ECX + 0x100),(uVar1 >> 3) + (uint)((uVar1 & 7) != 0));
  FUN_008ae013();
  return;
}


