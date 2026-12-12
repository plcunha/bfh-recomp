// 0072dab2 FUN_0072dab2 [[0072dab2, 0072db3b]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __thiscall FUN_0072dab2(int *param_1,undefined4 param_2)

{
  int iVar1;
  char cVar2;
  int *piVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined1 *puVar6;
  undefined1 auStack_10 [12];
  
  piVar3 = (int *)(**(code **)(*_DAT_01175464 + 0x18))(param_1 + 100);
  if ((piVar3 != (int *)0x0) && (cVar2 = (**(code **)(*piVar3 + 0xac))(), cVar2 != '\0')) {
    iVar1 = *piVar3;
    uVar4 = (**(code **)(*param_1 + 0x9c))();
    uVar4 = (**(code **)(*param_1 + 0x94))(param_2,uVar4);
    puVar6 = auStack_10;
    (**(code **)(iVar1 + 0xd8))(puVar6,uVar4);
    FUN_004874bd(puVar6,uVar4);
    return param_2;
  }
  uVar5 = (**(code **)(*param_1 + 0x9c))();
  uVar4 = param_2;
  (**(code **)(*param_1 + 0x94))(param_2,uVar5);
  FUN_004874bd(uVar4,uVar5);
  return param_2;
}


