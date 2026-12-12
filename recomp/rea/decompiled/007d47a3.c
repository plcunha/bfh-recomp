// 007d47a3 FUN_007d47a3 [[007d47a3, 007d489a]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007d47a3(int *param_1,undefined4 param_2)

{
  char cVar1;
  int iVar2;
  undefined4 uVar3;
  float10 fVar4;
  int iVar5;
  
  if ((char)param_1[3] != '\0') {
    (**(code **)(*param_1 + 0x17c))();
    (**(code **)(*param_1 + 0xec))();
    iVar2 = FUN_0091cb47();
    iVar5 = iVar2;
    FUN_00658aed(iVar2);
    cVar1 = FUN_00658005(iVar5);
    if (cVar1 == '\0') {
      (**(code **)(*param_1 + 0x28))();
      FUN_0091d03d();
    }
    else if (*(int **)(iVar2 + 0x4c) != (int *)0x0) {
      iVar5 = *param_1;
      uVar3 = (**(code **)(**(int **)(iVar2 + 0x4c) + 0x58))();
      (**(code **)(iVar5 + 0xdc))(uVar3);
      (**(code **)(*param_1 + 0xe8))(iVar2);
    }
    if (0.0 < (float)param_1[0x14]) {
      fVar4 = (float10)FUN_0050104d(param_1[0x17],0x3f800000);
      fVar4 = (float10)FUN_007d3d76((float)fVar4);
      FUN_007d3f58(_DAT_00deea74,_DAT_00deea74,_DAT_00d2b0e4,(float)fVar4);
    }
    FUN_007d4552(param_2);
    fVar4 = (float10)(**(code **)(*_DAT_011d6a34 + 0x1c))();
    param_1[0xc] = (int)(float)(fVar4 * (float10)(float)param_1[0x16] + (float10)(float)param_1[0xc]
                               );
    param_1[0x34] = 0;
    (**(code **)(*param_1 + 0xf0))(0);
  }
  return;
}


