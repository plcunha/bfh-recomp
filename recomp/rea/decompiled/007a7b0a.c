// 007a7b0a FUN_007a7b0a [[007a7b0a, 007a7b3d]]

void __fastcall FUN_007a7b0a(int param_1)

{
  char cVar1;
  undefined4 uVar2;
  
  if (*(int **)(param_1 + 0x24) != (int *)0x0) {
    uVar2 = (**(code **)(**(int **)(param_1 + 0x24) + 0x88))(&UNK_00e44dc7);
    cVar1 = ____9DU__char_traits_D_std__V__allocator_D_1__std__YA_NABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0_PBD_Z
                      (uVar2);
    if (cVar1 != '\0') {
      FUN_0092f975();
      return;
    }
  }
  return;
}


