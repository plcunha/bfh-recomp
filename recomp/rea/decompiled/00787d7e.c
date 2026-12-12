// 00787d7e FUN_00787d7e [[00787d7e, 00787dc0]]

undefined4 __fastcall FUN_00787d7e(int *param_1)

{
  uint uVar1;
  int iVar2;
  undefined4 uVar3;
  int *piVar4;
  
  uVar1 = (**(code **)(*param_1 + 0x10c))();
  iVar2 = (**(code **)(*param_1 + 0x108))();
  if ((uVar1 < 6) && (iVar2 - 1U < 2)) {
    piVar4 = (int *)FUN_00475a7c();
    piVar4 = (int *)(**(code **)(*piVar4 + 0x34))();
    uVar3 = (**(code **)(*piVar4 + 0x24))(iVar2,uVar1);
  }
  else {
    uVar3 = 0;
  }
  return uVar3;
}


