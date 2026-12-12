// 0073da09 FUN_0073da09 [[0073da09, 0073dbdb]]

void __thiscall FUN_0073da09(int param_1,uint *param_2)

{
  char cVar1;
  undefined1 uVar2;
  int *piVar3;
  int iVar4;
  uint uVar5;
  undefined4 uVar6;
  
  if ((*(byte *)(*(int *)(param_1 + 0x48) + 0x14) & 1) == 0) {
    piVar3 = (int *)FUN_00465d6f();
    iVar4 = (**(code **)(*piVar3 + 0x44))();
    if (*(int *)(iVar4 + 8) == 0) {
      cVar1 = (**(code **)(*piVar3 + 0x16c))();
      if (cVar1 != '\0') {
        piVar3 = (int *)(**(code **)(*piVar3 + 0x14))();
        piVar3 = (int *)(**(code **)(*piVar3 + 0xd0))();
                    /* WARNING: Could not recover jumptable at 0x0073da5b. Too many branches */
                    /* WARNING: Treating indirect jump as call */
        (**(code **)(*piVar3 + 0x28))();
        return;
      }
    }
    else {
      *(int *)(param_1 + 0x38) = *(int *)(param_1 + 0x2c);
      uVar5 = *(int *)(param_1 + 0x2c) + 1U & 3;
      *(uint *)(param_1 + 0x2c) = uVar5;
      *(uint *)(param_1 + 0x3c) = uVar5;
      iVar4 = (**(code **)(*piVar3 + 0x7c))(0);
      if (iVar4 == 0) {
        *(undefined4 *)(*(int *)(param_1 + 0x3c) * 0x24 + 8 + *(int *)(param_1 + 0x58)) = 0xffffffff
        ;
      }
      else {
        (**(code **)(*piVar3 + 0x7c))(0);
        (**(code **)(*piVar3 + 0x74))(0);
        uVar6 = FUN_0073a132();
        *(undefined4 *)(*(int *)(param_1 + 0x3c) * 0x24 + 8 + *(int *)(param_1 + 0x58)) = uVar6;
      }
      if (*(int *)(*(int *)(param_1 + 0x3c) * 0x24 + 8 + *(int *)(param_1 + 0x58)) !=
          *(int *)(*(int *)(param_1 + 0x38) * 0x24 + 8 + *(int *)(param_1 + 0x58))) {
        *param_2 = *param_2 | 1;
      }
      iVar4 = (**(code **)(*piVar3 + 0x7c))(1);
      if (iVar4 == 0) {
        *(undefined4 *)(*(int *)(param_1 + 0x3c) * 0x24 + 0xc + *(int *)(param_1 + 0x58)) =
             0xffffffff;
      }
      else {
        (**(code **)(*piVar3 + 0x7c))(1);
        (**(code **)(*piVar3 + 0x74))(1);
        uVar6 = FUN_0073a132();
        *(undefined4 *)(*(int *)(param_1 + 0x3c) * 0x24 + 0xc + *(int *)(param_1 + 0x58)) = uVar6;
      }
      if (*(int *)(*(int *)(param_1 + 0x3c) * 0x24 + 0xc + *(int *)(param_1 + 0x58)) !=
          *(int *)(*(int *)(param_1 + 0x38) * 0x24 + 0xc + *(int *)(param_1 + 0x58))) {
        *param_2 = *param_2 | 2;
      }
      iVar4 = (**(code **)(*piVar3 + 0x7c))(2);
      if (iVar4 == 0) {
        *(undefined4 *)(*(int *)(param_1 + 0x3c) * 0x24 + 0x10 + *(int *)(param_1 + 0x58)) =
             0xffffffff;
      }
      else {
        (**(code **)(*piVar3 + 0x7c))(2);
        (**(code **)(*piVar3 + 0x74))(2);
        uVar6 = FUN_0073a132();
        *(undefined4 *)(*(int *)(param_1 + 0x3c) * 0x24 + 0x10 + *(int *)(param_1 + 0x58)) = uVar6;
      }
      if (*(int *)(*(int *)(param_1 + 0x3c) * 0x24 + 0x10 + *(int *)(param_1 + 0x58)) !=
          *(int *)(*(int *)(param_1 + 0x38) * 0x24 + 0x10 + *(int *)(param_1 + 0x58))) {
        *param_2 = *param_2 | 4;
      }
      uVar2 = (**(code **)(*piVar3 + 0x150))();
      *(undefined1 *)(*(int *)(param_1 + 0x3c) * 0x24 + 0x20 + *(int *)(param_1 + 0x58)) = uVar2;
      if (*(char *)(*(int *)(param_1 + 0x3c) * 0x24 + 0x20 + *(int *)(param_1 + 0x58)) !=
          *(char *)(*(int *)(param_1 + 0x38) * 0x24 + 0x20 + *(int *)(param_1 + 0x58))) {
        *param_2 = *param_2 | 8;
      }
    }
  }
  return;
}


