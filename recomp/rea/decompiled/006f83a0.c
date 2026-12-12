// 006f83a0 FUN_006f83a0 [[006f83a0, 006f840a]]

void __thiscall FUN_006f83a0(int param_1,undefined4 param_2)

{
  int *piVar1;
  
  if ((*(int *)(param_1 + 0x1b0) != 0) && (piVar1 = *(int **)(param_1 + 0x40), piVar1 != (int *)0x0)
     ) {
    if (*(int *)(param_1 + 0x1a0) != 0) {
      (**(code **)(**(int **)(param_1 + 0x1a0) + 0xc))(param_1,param_2);
      (**(code **)(**(int **)(param_1 + 0x1a0) + 0x10))(*(undefined4 *)(param_1 + 0x1b0),0);
    }
    FUN_00894d22(0,0xffffffff);
    (**(code **)(*piVar1 + 0x58))
              (*(undefined4 *)(*(int *)(param_1 + 0x1b0) + 0x10),
               *(undefined4 *)(*(int *)(param_1 + 0x1b0) + 0x14));
  }
  return;
}


