// 0070721a FUN_0070721a [[0070721a, 007073d4]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_0070721a(int *param_1,undefined4 param_2,undefined4 param_3)

{
  char cVar1;
  uint uVar2;
  int iVar3;
  float *pfVar4;
  int *piVar5;
  int iVar6;
  uint uVar7;
  undefined1 auStack_20 [12];
  float fStack_14;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  if (*(char *)((int)param_1 + 0x169) != '\0') {
    uVar2 = FUN_008649c7();
    if ((uint)param_1[0x5e] < uVar2) {
      iVar3 = FUN_008649c7();
      iVar3 = iVar3 - param_1[0x5e];
      fStack_8 = (float)iVar3;
      if (iVar3 < 0) {
        fStack_8 = fStack_8 + _DAT_00d26090;
      }
      pfVar4 = (float *)(**(code **)(*(int *)param_1[-1] + 0x60))();
      fStack_14 = (float)param_1[0x5b] - *pfVar4;
      fStack_10 = (float)param_1[0x5c] - pfVar4[1];
      fStack_c = (float)param_1[0x5d] - pfVar4[2];
      FUN_0065b1f5(auStack_20,fStack_8);
      piVar5 = (int *)(**(code **)(*(int *)(param_1[-1] + 0x1c4) + 0x84))(0);
      if (piVar5 != (int *)0x0) {
        iVar3 = (**(code **)(*piVar5 + 0x54))();
        if (iVar3 != 0) {
          iVar6 = (**(code **)(**(int **)(iVar3 + 0x24) + 0x10))();
          if (iVar6 == DAT_00e99668) {
            iVar6 = (**(code **)(*(int *)(iVar3 + 0x194) + 0x7c))(0);
            if (iVar6 == param_1[-1]) {
              (**(code **)(*(int *)(iVar3 + 0x19c) + 0x6c))
                        (1,auStack_20,*(undefined4 *)(param_1[0x62] + 0xdc));
            }
          }
        }
      }
      *(undefined1 *)((int)param_1 + 0x169) = 0;
    }
  }
  iVar3 = (**(code **)(*param_1 + 0xdc))();
  if (3 < iVar3) {
    uVar2 = FUN_008649c7();
    if ((uint)param_1[0x57] <= uVar2) {
      if ((*(char *)(param_1[0x62] + 0xd4) == '\0') || ((char)param_1[0x5a] != '\0')) {
        cVar1 = FUN_006edce8(-(uint)(param_1 != (int *)0x10) & (uint)param_1,0);
        if (cVar1 == '\0') {
          (**(code **)(*param_1 + 0x3c))(param_1[0x57]);
        }
      }
      else {
        FUN_006eef04(0);
      }
    }
  }
  iVar3 = param_1[0x62];
  piVar5 = *(int **)(iVar3 + 200);
  do {
    if (piVar5 == *(int **)(iVar3 + 0xcc)) {
      FUN_007277d9(param_2,param_3);
      return;
    }
    if (*(char *)(*piVar5 + 0x165 + (int)param_1) != '\0') {
      if (piVar5[1] == 0) {
        uVar2 = FUN_008649c7();
        uVar7 = piVar5[3] + param_1[8];
      }
      else {
        if (piVar5[1] != 2) goto LAB_007073ac;
        uVar2 = FUN_008649c7();
        uVar7 = piVar5[3] + param_1[9];
      }
      if (uVar7 <= uVar2) {
        FUN_00706c74(piVar5);
      }
    }
LAB_007073ac:
    iVar3 = param_1[0x62];
    piVar5 = piVar5 + 4;
  } while( true );
}


