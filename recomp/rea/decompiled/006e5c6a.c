// 006e5c6a FUN_006e5c6a [[006e5c6a, 006e5cae]]

void __fastcall FUN_006e5c6a(int param_1)

{
  char cVar1;
  undefined4 uVar2;
  
  if ((*(char *)(param_1 + 0x269) == '\0') && (*(int *)(param_1 + 0x1a4) != 0)) {
    uVar2 = (**(code **)(**(int **)(param_1 + 0x1a4) + 0x88))(&UNK_00dfbee7);
    cVar1 = ____9DU__char_traits_D_std__V__allocator_D_1__std__YA_NABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0_PBD_Z
                      (uVar2);
    if (cVar1 != '\0') {
      FUN_0092f975();
      return;
    }
  }
  return;
}


