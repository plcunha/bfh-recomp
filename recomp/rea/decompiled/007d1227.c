// 007d1227 FUN_007d1227 [[007d1227, 007d124a]]

int __fastcall FUN_007d1227(int param_1)

{
  int iVar1;
  int iVar2;
  
  if (*(int *)(param_1 + 0xa4) < 1) {
    return 0;
  }
  if (*(int *)(param_1 + 0xa0) == 0) {
    iVar1 = 0;
  }
  else {
    iVar1 = *(int *)(*(int *)(param_1 + 0xa0) + 4);
  }
  if (iVar1 == 0) {
    return 0;
  }
  if ((*(uint *)(iVar1 + 0x14) & 0x1000000) != 0) {
    *(int *)(iVar1 + 0x1c) = iVar1;
    return iVar1;
  }
  iVar2 = *(int *)(iVar1 + 0x1c);
  if (iVar2 == 0) {
    iVar2 = FUN_0091cb47();
    *(int *)(iVar1 + 0x1c) = iVar2;
  }
  return iVar2;
}


