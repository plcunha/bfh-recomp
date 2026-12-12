// 00732f52 FUN_00732f52 [[00732f52, 00732faa]]

void __thiscall FUN_00732f52(int param_1,undefined4 param_2)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  undefined4 *puVar4;
  
  *(undefined4 *)(param_1 + 4) = param_2;
  iVar2 = (**(code **)(*(int *)(*(int *)(param_1 + 8) + 0x194) + 0x78))();
  puVar4 = *(undefined4 **)(iVar2 + 4);
  if (puVar4 != *(undefined4 **)(iVar2 + 8)) {
    do {
      piVar1 = (int *)*puVar4;
      iVar3 = (**(code **)(*piVar1 + 0xd0))();
      if (iVar3 != 0) {
        iVar3 = (**(code **)(*piVar1 + 0xd0))();
        if (*(int **)(iVar3 + 0x18) != (int *)0x0) {
          (**(code **)(**(int **)(iVar3 + 0x18) + 0x10))(param_2);
        }
      }
      puVar4 = puVar4 + 1;
    } while (puVar4 != *(undefined4 **)(iVar2 + 8));
  }
  return;
}


