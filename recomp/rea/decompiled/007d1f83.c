// 007d1f83 FUN_007d1f83 [[007d1f83, 007d2005]]

void __thiscall FUN_007d1f83(int *param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  int *piVar2;
  undefined1 *puVar3;
  undefined1 auStack_1c [12];
  undefined4 uStack_10;
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  if ((char)param_1[3] != '\0') {
    iVar1 = (**(code **)(*param_1 + 0x2c))();
    if ((iVar1 == 0) || ((char)param_1[0x4f] == '\0')) {
      (**(code **)(*param_1 + 0x60))(param_3);
      puVar3 = auStack_1c;
      (**(code **)(*param_1 + 0x40))(puVar3,param_2);
      FUN_00492e69(puVar3,param_2);
      uStack_10 = 0;
      uStack_c = 0;
      uStack_8 = 0;
      FUN_006cbcd1(auStack_1c,param_3);
      (**(code **)(*param_1 + 0x70))(&uStack_10);
    }
    else {
      piVar2 = (int *)(**(code **)(*param_1 + 0x2c))();
      (**(code **)(*piVar2 + 0x98))(param_2,param_3);
    }
  }
  return;
}


