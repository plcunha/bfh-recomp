// 006f99cb FUN_006f99cb [[006f99cb, 006f99e4]]

int __fastcall FUN_006f99cb(int *param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = param_1 + 0xaa;
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*param_1 + 0x14))(1);
  }
  return iVar2;
}


