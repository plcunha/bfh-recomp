// 0074c926 FUN_0074c926 [[0074c926, 0074ca77]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_0074c926(int *param_1,float param_2,uint param_3)

{
  float fVar1;
  char cVar2;
  int iVar3;
  int *piVar4;
  int iVar5;
  
  if ((param_3 & 4) == 0) {
    iVar3 = (**(code **)(*_DAT_011fd0b4 + 0x30))();
    piVar4 = (int *)FUN_00465d6f();
    if ((piVar4 != (int *)0x0) && (iVar3 != 0)) {
      iVar5 = (**(code **)(*piVar4 + 0x10))();
      if (iVar3 == iVar5) {
        FUN_00747cfa(param_2);
        FUN_00748d43(param_2);
      }
    }
    param_1[0xaa] = (int)((float)param_1[0xaa] + param_2);
    if (piVar4 != (int *)0x0) {
      if (iVar3 != 0) {
        iVar5 = (**(code **)(*piVar4 + 0x10))();
        if (iVar3 == iVar5) {
          if ((float)param_1[0x116] <= 1.0 / *_DAT_01124dcc) {
            fVar1 = (float)param_1[0x116] + param_2;
          }
          else {
            FUN_0074c744();
            fVar1 = 0.0;
          }
          param_1[0x116] = (int)fVar1;
        }
      }
      piVar4 = (int *)(**(code **)(*piVar4 + 0x10))();
      if (piVar4 != (int *)0x0) {
        cVar2 = (**(code **)(*piVar4 + 0xd0))();
        if (cVar2 == '\0') {
          if (param_1[0xcb] != 9) {
            (**(code **)(param_1[0x96] + 0x18))(param_1[0xcb],0,0,1);
            param_1[0xcb] = 9;
          }
        }
        else if (param_1[0xcb] == 9) {
          iVar3 = (**(code **)(param_1[0x96] + 0x1c))();
          param_1[0xcb] = iVar3;
          (**(code **)(param_1[0x96] + 0x18))(5,0,0,1);
        }
      }
    }
    FUN_0065a763(param_2,param_3);
  }
  else {
    iVar3 = (**(code **)(*param_1 + 0xd0))();
    if (iVar3 != 0) {
      FUN_0065a763(param_2,param_3);
    }
  }
  return;
}


