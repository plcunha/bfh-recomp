// 006b05fb FUN_006b05fb [[006b05fb, 006b0605]]

int __fastcall FUN_006b05fb(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 4);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x19c) + 0x14))(1);
  }
  return iVar2;
}


