// 006a7964 FUN_006a7964 [[006a7964, 006a7a41]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_006a7964(int param_1)

{
  char cVar1;
  int *piVar2;
  int iVar3;
  int *piVar4;
  int iStack_8;
  
  iVar3 = 0;
  iStack_8 = param_1;
  if (*(int *)(param_1 + 0x174) != 0) {
    FUN_00895523();
  }
  if (*(int **)(param_1 + 0x178) != (int *)0x0) {
    (**(code **)(**(int **)(param_1 + 0x178) + 0x5c))();
  }
  iStack_8 = 0;
  FUN_004a4436(&iStack_8);
  *(undefined4 *)(param_1 + 0x124) = 0;
  *(undefined4 *)(param_1 + 0x17c) = 0;
  *(undefined1 *)(param_1 + 0x197) = 0;
  *(undefined4 *)(param_1 + 0x180) = 0;
  *(undefined1 *)(param_1 + 0x2ab) = 0;
  piVar4 = (int *)(param_1 + 0x68);
  do {
    if ((int *)*piVar4 != (int *)0x0) {
      piVar2 = (int *)(**(code **)(*(int *)*piVar4 + 0x50))(_DAT_00d3a984,_DAT_00d3a984);
      if (piVar2 != (int *)0x0) {
        (**(code **)(*piVar2 + 0xbc))();
      }
      piVar2 = (int *)FUN_0050e7ad();
      if (piVar2 != (int *)0x0) {
        cVar1 = (**(code **)(*piVar2 + 0x20c))();
        if (cVar1 == '\0') {
          *(undefined1 *)(iVar3 + 0x2a8 + param_1) = 0;
          goto LAB_006a7a1e;
        }
      }
      piVar2 = (int *)FUN_004753e9();
      (**(code **)(*piVar2 + 0x2c))();
      *(undefined1 *)(iVar3 + 0x2a8 + param_1) = 1;
      piVar4[0x14] = -1;
    }
LAB_006a7a1e:
    iVar3 = iVar3 + 1;
    piVar4 = piVar4 + 1;
    if (2 < iVar3) {
      FUN_006a5d63();
      *(undefined2 *)(param_1 + 0x2a8) = 0;
      *(undefined1 *)(param_1 + 0x2aa) = 0;
      return;
    }
  } while( true );
}


