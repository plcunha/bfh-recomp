// 00788121 FUN_00788121 [[00788121, 0078814d]]

uint __thiscall FUN_00788121(int *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  uint in_EAX;
  undefined4 uVar2;
  uint uVar3;
  
  if ((int *)param_1[0x14] == (int *)0x0) {
    uVar3 = in_EAX & 0xffffff00;
  }
  else {
    iVar1 = *(int *)param_1[0x14];
    uVar2 = (**(code **)(*param_1 + 0x14))(param_4);
    uVar3 = (**(code **)(iVar1 + 0x1c))(param_2,param_3,uVar2);
  }
  return uVar3;
}


