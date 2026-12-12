// 007881ed FUN_007881ed [[007881ed, 00788227]]

undefined4 __fastcall FUN_007881ed(int *param_1)

{
  int iVar1;
  int *piVar2;
  undefined4 uVar3;
  undefined4 unaff_retaddr;
  
  piVar2 = (int *)FUN_00475a7c();
  piVar2 = (int *)(**(code **)(*piVar2 + 0x34))();
  iVar1 = *piVar2;
  uVar3 = (**(code **)(*param_1 + 0x140))();
  uVar3 = (**(code **)(iVar1 + 0x1c))(uVar3);
  FUN_0044e15a(uVar3);
  return unaff_retaddr;
}


