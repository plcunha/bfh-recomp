// 007d3dc6 thunk_FUN_007d0a28 [[007d3dc6, 007d3dca]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall thunk_FUN_007d0a28(int *param_1)

{
  int *piVar1;
  int *piVar2;
  int iVar3;
  float10 fVar4;
  float fVar5;
  undefined4 uVar6;
  
  if ((((*_DAT_0112e288 != 1) && (iVar3 = param_1[0x1a], param_1[0x1a] = param_1[0x19], iVar3 < 1))
      && (piVar1 = (int *)(**(code **)(*param_1 + 0x28))(), piVar1 != (int *)0x0)) &&
     ((piVar2 = (int *)FUN_0091cb47(), piVar1 == piVar2 &&
      (iVar3 = (**(code **)(*(int *)piVar1[9] + 0x10))(), iVar3 == _DAT_00e99820)))) {
    uVar6 = 0;
    fVar4 = (float10)(**(code **)(*piVar1 + 0x90))(0);
    fVar5 = (float)fVar4;
    (**(code **)(*piVar1 + 0x60))(fVar5);
    FUN_007cae0a(fVar5,uVar6);
  }
  return;
}


