// 006ac3ef FUN_006ac3ef [[006ac3ef, 006ac53c]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_006ac3ef(int *param_1)

{
  char cVar1;
  undefined4 uVar2;
  int iVar3;
  int *piVar4;
  undefined4 uVar5;
  int *piStack_8;
  
  param_1[0x1d] = 0;
  param_1[0x1e] = 0;
  param_1[0x1f] = 0;
  param_1[0x20] = 0;
  param_1[0x21] = 0;
  param_1[0x22] = 0;
  piStack_8 = (int *)param_1[0x34];
  if (param_1[6] == 0) {
    uVar2 = 0;
  }
  else {
    uVar2 = *(undefined4 *)(param_1[6] + 4);
  }
  (**(code **)(param_1[2] + 0xc0))(uVar2,0);
  cVar1 = FUN_006abc54();
  if ((piStack_8 != (int *)0x0) && ((param_1[-0x58] != 0 || (cVar1 == '\0')))) {
    cVar1 = (**(code **)(*_DAT_0116f628 + 0x158))();
    if (cVar1 != '\0') {
      (**(code **)(*_DAT_011fd0ac + 0xd4))(piStack_8,0x1d,0);
    }
    (**(code **)(*piStack_8 + 0x54))(0,2);
  }
  *(undefined1 *)(param_1 + 0x2c) = 0;
  if (param_1[0x4e] != 0) {
    FUN_0087ea25(0);
    cVar1 = FUN_0046659c();
    if (cVar1 != '\0') {
      *(undefined1 *)(param_1[0x4e] + 0x60) = 1;
    }
  }
  (**(code **)(param_1[2] + 0x84))();
  (**(code **)(*(int *)param_1[-0x54] + 0x150))();
  uVar5 = 0;
  uVar2 = (**(code **)(*param_1 + 0x10))(0);
  FUN_006a62ac(0x18,uVar2,uVar5);
  FUN_00726317(1);
  iVar3 = (**(code **)(*param_1 + 0x10))();
  if (iVar3 != 0) {
    piVar4 = (int *)(**(code **)(*param_1 + 0x10))();
    (**(code **)(*piVar4 + 0x58))(0,0xffffffff,0);
    piVar4 = (int *)(**(code **)(*param_1 + 0x10))();
    (**(code **)(*piVar4 + 0x130))(0);
  }
  piStack_8 = (int *)0x0;
  FUN_0050163c(&piStack_8);
  FUN_007814dd();
  return;
}


