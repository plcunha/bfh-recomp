// 006ad403 FUN_006ad403 [[006ad403, 006ad4d0]]

void __fastcall FUN_006ad403(int param_1)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  float10 fVar4;
  
  fVar4 = (float10)FUN_006aa2b5(7);
  *(float *)(param_1 + 0x1d0) = (float)fVar4;
  iVar1 = *(int *)(param_1 + 0x1c4);
  *(undefined4 *)(param_1 + 0x1c8) = 0;
  FUN_006ac83f(*(undefined4 *)(param_1 + 0x110));
  if (((*(int *)(param_1 + 0x10c) == 1) && (*(int *)(param_1 + 0x110) == 0)) ||
     (*(int *)(param_1 + 0x110) == 1)) {
    FUN_00878862();
  }
  iVar2 = *(int *)(param_1 + -0x19c);
  uVar3 = (**(code **)(*(int *)(param_1 + -8) + 0x10))(0);
  (**(code **)(iVar2 + 0x100))(0x42,uVar3);
  *(undefined4 *)(param_1 + 0x10c) = *(undefined4 *)(param_1 + 0x110);
  iVar2 = *(int *)(param_1 + -0x19c);
  uVar3 = (**(code **)(*(int *)(param_1 + -8) + 0x10))(0);
  (**(code **)(iVar2 + 0x100))(0x43,uVar3);
  FUN_006a5d63();
  FUN_006a83e6();
  *(undefined4 *)(param_1 + 0x1cc) =
       *(undefined4 *)((iVar1 * 7 + *(int *)(param_1 + 0x1c4)) * 4 + 0x11c9858);
  return;
}


