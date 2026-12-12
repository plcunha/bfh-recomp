// 0072953b FUN_0072953b [[0072953b, 00729645]]

void __fastcall FUN_0072953b(int param_1)

{
  int *piVar1;
  undefined4 uVar2;
  int iVar3;
  int iVar4;
  undefined1 *puVar5;
  undefined1 auStack_4c [64];
  int iStack_c;
  int iStack_8;
  
  if (((*(char *)(*(int *)(param_1 + 0x8c) + 0x4c) != '\0') &&
      (*(char *)(*(int *)(param_1 + 0x8c) + 0x4d) != '\0')) &&
     (piVar1 = (int *)FUN_00465d6f(), piVar1 != (int *)0x0)) {
    piVar1 = (int *)(**(code **)(*piVar1 + 0xc))(DAT_00e9958c);
    for (piVar1 = (int *)(**(code **)(*piVar1 + 0xec))(); piVar1 != (int *)0x0;
        piVar1 = (int *)piVar1[0xe]) {
      iVar3 = (**(code **)(*piVar1 + 0xc))(DAT_00e99570);
      if (iVar3 != 0) {
        FUN_00469c37();
        uVar2 = (**(code **)(**(int **)(param_1 + -4) + 0x78))();
        FUN_0084fe17(uVar2);
        puVar5 = auStack_4c;
        uVar2 = (**(code **)(*piVar1 + 0x78))(puVar5);
        FUN_008500ca(uVar2,puVar5);
      }
    }
  }
  FUN_00494020();
  iStack_c = param_1 + 0x134;
  FUN_00494020();
  for (iVar3 = (**(code **)(**(int **)(param_1 + -4) + 0xec))(); iVar3 != 0;
      iVar3 = *(int *)(iVar3 + 0x38)) {
    iStack_8 = iVar3;
    (**(code **)(**(int **)(iVar3 + 0x24) + 0x28))();
    iVar4 = _find___basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QBEIPBDII_Z
                      (&UNK_00e14c28,0,4);
    if (iVar4 == -1) {
      _find___basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QBEIPBDII_Z
                (&UNK_00e14c30,0,4);
    }
    FUN_0050b473(&iStack_8);
  }
  return;
}


