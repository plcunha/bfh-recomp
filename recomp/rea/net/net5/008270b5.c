// 008270b5 FUN_008270b5 [[008270b5, 00827189]]

void FUN_008270b5(void)

{
  undefined4 *puVar1;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf90(0x24);
  FUN_0081408c(*(undefined4 *)(extraout_ECX + 0x468),0x5c1);
  FUN_0081401c(0);
  FUN_0084924a(5);
  *(undefined4 *)(unaff_EBP + -0x30) = *(undefined4 *)(unaff_EBP + 8);
  FUN_00813f05(unaff_EBP + -0x30,0x20);
  _substr___basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QBE_AV12_II_Z
            (unaff_EBP + -0x2c,0,200);
  *(undefined4 *)(unaff_EBP + -4) = 0;
  FUN_0059d182();
  puVar1 = *(undefined4 **)(extraout_ECX + 0x46c);
  if (*(char *)(puVar1 + 8) == '\0') {
    (**(code **)(**(int **)(extraout_ECX + 0x45c) + 8))
              (*puVar1,(uint)((puVar1[6] & 7) != 0) + ((uint)puVar1[6] >> 3));
  }
  else {
    puVar1[9] = 0;
    *(undefined1 *)(puVar1 + 8) = 0;
  }
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  FUN_008ae013();
  return;
}


