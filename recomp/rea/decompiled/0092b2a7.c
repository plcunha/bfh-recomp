// 0092b2a7 FUN_0092b2a7 [[0092b2a7, 0092b2eb]]

void __thiscall FUN_0092b2a7(int param_1,undefined4 *param_2)

{
  int *piVar1;
  undefined4 *puVar2;
  
  if (*(int *)(param_1 + 0xa4) == 0) {
    puVar2 = (undefined4 *)FUN_0040329c(8);
    if (puVar2 == (undefined4 *)0x0) {
      puVar2 = (undefined4 *)0x0;
    }
    else {
      *puVar2 = 1;
      puVar2[1] = param_1;
    }
    *(undefined4 **)(param_1 + 0xa4) = puVar2;
  }
  piVar1 = *(int **)(param_1 + 0xa4);
  *piVar1 = *piVar1 + 1;
  *param_2 = piVar1;
  return;
}


