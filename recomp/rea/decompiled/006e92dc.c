// 006e92dc FUN_006e92dc [[006e6cd7, 006e6d58] [006e92dc, 006e9329]]

void __fastcall FUN_006e92dc(int param_1)

{
  int *piVar1;
  int *piVar2;
  undefined4 uVar3;
  int iVar4;
  undefined4 unaff_ESI;
  
  if (*(int *)(param_1 + 0x40) == 0) {
    iVar4 = 0;
  }
  else {
    iVar4 = *(int *)(*(int *)(param_1 + 0x40) + 4);
  }
  if (iVar4 != 0) {
    if (*(int *)(param_1 + 0x44) == 0) {
      iVar4 = 0;
    }
    else {
      iVar4 = *(int *)(*(int *)(param_1 + 0x44) + 4);
    }
    if ((iVar4 != 0) && (iVar4 = FUN_00465d6f(), iVar4 != 0)) {
      if (*(int *)(param_1 + 0xb8) != 0) {
        if (*(int *)(param_1 + 0x3c) == 0) {
          iVar4 = 0;
        }
        else {
          iVar4 = *(int *)(*(int *)(param_1 + 0x3c) + 4);
        }
        if (((iVar4 != 0) && (piVar1 = (int *)FUN_00465d6f(unaff_ESI), piVar1 != (int *)0x0)) &&
           (iVar4 = (**(code **)(*piVar1 + 0x4c))(), iVar4 != 0)) {
          piVar2 = (int *)(**(code **)(*piVar1 + 0x4c))();
          uVar3 = (**(code **)(*piVar2 + 0x2c))();
          *(undefined4 *)(param_1 + 0xbc) = uVar3;
          (**(code **)(*piVar1 + 0x5c))(*(undefined4 *)(param_1 + 0xb8));
          iVar4 = *piVar1;
          uVar3 = (**(code **)(**(int **)(param_1 + 0xb8) + 0x2c))();
          (**(code **)(iVar4 + 0x50))(uVar3);
        }
      }
      return;
    }
  }
  return;
}


