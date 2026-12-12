// 007ab0ca FUN_007ab0ca [[007ab0ca, 007ab0fa]]

void __fastcall FUN_007ab0ca(int *param_1)

{
  int iVar1;
  
  FUN_0065a12a();
  FUN_0091cb47();
  iVar1 = FUN_00465d6f();
  if (iVar1 != 0) {
    *(undefined1 *)((int)param_1 + 0x20d) = 1;
    (**(code **)(*param_1 + 0x54))(0,0x800);
  }
  return;
}


