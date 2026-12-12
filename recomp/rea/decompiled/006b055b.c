// 006b055b FUN_006b055b [[006b055b, 006b0574]]

int __fastcall FUN_006b055b(int *param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = param_1 + 0x68;
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*param_1 + 0x14))(1);
  }
  return iVar2;
}


