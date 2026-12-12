// 006a9b96 FUN_006a9b96 [[006a9b96, 006a9bed]]

undefined4 __thiscall FUN_006a9b96(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  
  if (*(int *)(param_2 + 0x14) != 0) {
    for (iVar2 = *(int *)(param_1 + 0x334); iVar2 != *(int *)(param_1 + 0x338); iVar2 = iVar2 + 0x20
        ) {
      iVar1 = FUN_0085924a();
      if (iVar1 == 0) {
        return *(undefined4 *)(iVar2 + 0x1c);
      }
    }
  }
  return 0;
}


