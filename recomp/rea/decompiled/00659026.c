// 00659026 FUN_00659026 [[00659026, 00659059]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined1 __fastcall FUN_00659026(int *param_1)

{
  int *piVar1;
  undefined1 in_AL;
  char cVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  int *piVar5;
  int iVar6;
  
  if ((int *)param_1[9] == (int *)0x0) {
    return in_AL;
  }
  uVar3 = (**(code **)(*(int *)param_1[9] + 0x88))(&UNK_00dca963);
  cVar2 = ____9DU__char_traits_D_std__V__allocator_D_1__std__YA_NABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0_PBD_Z
                    (uVar3);
  uVar3 = _DAT_00d3a868;
  if (cVar2 != '\0') {
    piVar1 = (int *)param_1[9];
    cVar2 = FUN_0092974f();
    if ((cVar2 == '\0') && (piVar1 != (int *)0x0)) {
      uVar4 = (**(code **)(*piVar1 + 0x88))(&UNK_00e9e957);
      cVar2 = ____9DU__char_traits_D_std__V__allocator_D_1__std__YA_NABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0_PBD_Z
                        (uVar4);
      if (cVar2 != '\0') {
        if ((_DAT_011d99f0 != (int *)0x0) &&
           (piVar5 = (int *)(**(code **)(*_DAT_011df160 + 0x30))(uVar3,_DAT_00e655b0,0),
           piVar5 != (int *)0x0)) {
          (**(code **)(*piVar5 + 0x14))(param_1);
          iVar6 = *_DAT_011d99f0;
          uVar3 = (**(code **)(*piVar1 + 0x88))();
          iVar6 = (**(code **)(iVar6 + 0x14))(uVar3);
          if (iVar6 != 0) {
            FUN_0092f86f(iVar6);
            (**(code **)(*param_1 + 0x4c))(_DAT_00e655b0,piVar5);
            (**(code **)(*piVar5 + 8))();
            return 1;
          }
          piVar5[2] = 0;
          (**(code **)(*piVar5 + 8))();
        }
        return 0;
      }
    }
    return 1;
  }
  return 0;
}


