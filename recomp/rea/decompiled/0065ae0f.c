// 0065ae0f FUN_0065ae0f [[0065ae0f, 0065b04e]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_0065ae0f(float param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  float fVar2;
  int iVar3;
  int *piVar4;
  int iVar5;
  uint uVar6;
  float10 fVar7;
  float10 fVar8;
  float afStack_34 [6];
  int aiStack_1c [3];
  float fStack_10;
  int iStack_c;
  float fStack_8;
  
  fStack_10 = param_1;
  piVar4 = (int *)FUN_00465d6f();
  iStack_c = (**(code **)(*piVar4 + 0xc))(_DAT_00e9958c);
  iVar3 = *(int *)((int)param_1 + 0x24);
  aiStack_1c[0] = FUN_0074e89f();
  aiStack_1c[1] = FUN_0074e8a6();
  aiStack_1c[2] = FUN_0074e8ad();
  iVar1 = iVar3 + 0x360;
  FUN_0044e15a(iVar1);
  fVar7 = (float10)FUN_0048f7f6();
  if (((float10)_DAT_00d259c4 < fVar7) && (iVar5 = (**(code **)(*piVar4 + 0x7c))(0), iVar5 != 0)) {
    piVar4 = (int *)(**(code **)(*piVar4 + 0x7c))(0);
    iVar5 = (**(code **)(*piVar4 + 0x50))(_DAT_00d3a984,_DAT_00d3a984);
    if (iVar5 != 0) {
      piVar4 = (int *)(**(code **)(*piVar4 + 0x50))(_DAT_00d3a984,_DAT_00d3a984);
      iVar5 = (**(code **)(*piVar4 + 0xa0))();
      if (iVar5 != 0) {
        iVar5 = 0;
        do {
          FUN_0044e15a(iVar1);
          if (*(float *)((int)afStack_34 + iVar5 + 0xc) != 0.0) {
            FUN_0044e15a(iVar1);
            fVar7 = (float10)FUN_005182d1(*(undefined4 *)((int)aiStack_1c + iVar5));
            fStack_8 = (float)(fVar7 * (float10)*(float *)((int)afStack_34 + iVar5));
            FUN_0065b65b(*(undefined4 *)((int)aiStack_1c + iVar5),fStack_8);
          }
          iVar5 = iVar5 + 4;
        } while (iVar5 < 0xc);
      }
    }
  }
  FUN_0044e15a(iVar3 + 800);
  fVar8 = (float10)FUN_0048f7f6();
  fVar7 = (float10)0;
  if (((fVar8 <= fVar7) || (*(int *)(iVar3 + 0x32c) != -1)) || (*(int *)(iStack_c + 0x34) != 0)) {
    if ((_DAT_011c805c & 1) == 0) {
      _DAT_011c805c = _DAT_011c805c | 1;
      _DAT_011c8050 = (float)fVar7;
      _DAT_011c8054 = (float)fVar7;
      _DAT_011c8058 = (float)fVar7;
    }
    FUN_0065a46b(&DAT_011c8050,param_3);
    fVar7 = (float10)FUN_0048f7f6();
    if (fVar7 < (float10)_DAT_00d259c4 == (fVar7 == (float10)_DAT_00d259c4)) {
      uVar6 = 0;
      do {
        iVar1 = *(int *)((int)aiStack_1c + uVar6);
        if ((iVar1 != 0x40) && (*(float *)(&DAT_011c8050 + uVar6) != 0.0)) {
          fVar7 = (float10)FUN_005182d1(iVar1);
          fVar2 = (float)fVar7;
          if (fVar2 != 0.0) {
            fVar7 = (float10)FUN_0065b179(fVar2);
            fStack_10 = (float)fVar7;
            fVar7 = (float10)FUN_0065b179(*(undefined4 *)(&DAT_011c8050 + uVar6));
            if (((float10)fStack_10 != fVar7) ||
               (ABS(*(float *)(&DAT_011c8050 + uVar6)) <= ABS(fVar2))) goto LAB_0065b038;
          }
          FUN_0065b65b(iVar1,*(undefined4 *)(&DAT_011c8050 + uVar6));
        }
LAB_0065b038:
        uVar6 = uVar6 + 4;
      } while (uVar6 < 9);
    }
  }
  return;
}


