// 007654ab FUN_007654ab [[007654ab, 007654b5]]

int __fastcall FUN_007654ab(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 4);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x370) + 0x14))(1);
  }
  return iVar2;
}


