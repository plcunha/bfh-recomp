// 006a8c62 FUN_006a8c62 [[006a8c62, 006a8da3]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006a8c62(int param_1,char param_2)

{
  int iVar1;
  char cVar2;
  int iVar3;
  undefined4 uVar4;
  int *piVar5;
  float10 fVar6;
  
  if (param_2 != *(char *)(param_1 + 0x378)) {
    if (param_2 == '\0') {
      iVar3 = *(int *)(param_1 + 0x50);
      piVar5 = (int *)(**(code **)(*(int *)(param_1 + 0x194) + 0x10))();
      if (((iVar3 != 0) && (*(char *)(iVar3 + 0xf9) != '\0')) ||
         ((piVar5 != (int *)0x0 && (cVar2 = (**(code **)(*piVar5 + 0x7c))(), cVar2 == '\0')))) {
        FUN_008788d3();
        FUN_0087892d();
      }
    }
    else if (*(char *)(param_1 + 0x46d) != '\0') {
      fVar6 = (float10)FUN_006a680f();
      if ((float10)*_DAT_0111e3d8 < fVar6) {
        FUN_008788c4();
        FUN_0087891e();
      }
      *(undefined1 *)(param_1 + 0x46d) = 0;
      iVar3 = (**(code **)(*(int *)(param_1 + 0x198) + 0x14))(*(undefined4 *)(param_1 + 0x24c));
      if ((iVar3 != 0) && (cVar2 = FUN_006ee8c5(), cVar2 == '\0')) {
        iVar3 = FUN_006edc7a();
        if (iVar3 == 3) {
          FUN_006ed75e();
        }
        cVar2 = (**(code **)(*DAT_0116f628 + 0x158))();
        if ((cVar2 != '\0') && (iVar3 = FUN_006a8341(), iVar3 != 0)) {
          iVar1 = *(int *)(param_1 + 0x194);
          uVar4 = (**(code **)(iVar1 + 0x1bc))(iVar3);
          (**(code **)(iVar1 + 0x80))(iVar3,uVar4);
        }
      }
    }
    *(char *)(param_1 + 0x378) = param_2;
    if (*(int *)(param_1 + 0x24c) != -1) {
      *(undefined4 *)(param_1 + 0x2ac) = 0;
      (**(code **)(*(int *)(param_1 + 0x19c) + 0x48))();
    }
    return;
  }
  return;
}


