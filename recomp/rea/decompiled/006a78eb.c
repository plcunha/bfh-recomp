// 006a78eb FUN_006a78eb [[006a78eb, 006a7963]]

void __fastcall FUN_006a78eb(int *param_1)

{
  char cVar1;
  int iVar2;
  int *piVar3;
  int *piStack_8;
  
  *(undefined1 *)(param_1 + 0x2c) = 0;
  piStack_8 = param_1;
  if (param_1[0x4e] != 0) {
    FUN_0087ea25(0);
    cVar1 = FUN_0046659c();
    if (cVar1 != '\0') {
      *(undefined1 *)(param_1[0x4e] + 0x60) = 1;
    }
  }
  (**(code **)(param_1[2] + 0x84))();
  iVar2 = (**(code **)(*param_1 + 0x10))();
  if (iVar2 != 0) {
    piVar3 = (int *)(**(code **)(*param_1 + 0x10))();
    (**(code **)(*piVar3 + 0x58))(0,0xffffffff,0);
  }
  piStack_8 = (int *)0x0;
  FUN_0050163c(&piStack_8);
  FUN_007814dd();
  return;
}


