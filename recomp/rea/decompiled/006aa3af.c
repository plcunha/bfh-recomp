// 006aa3af FUN_006aa3af [[006aa3af, 006aa3e3]]

void __thiscall FUN_006aa3af(int param_1,int param_2)

{
  undefined4 *puVar1;
  
  puVar1 = (undefined4 *)**(undefined4 **)(param_1 + 200);
  while( true ) {
    if (puVar1 == *(undefined4 **)(param_1 + 200)) {
      return;
    }
    if (puVar1[2] == param_2) break;
    puVar1 = (undefined4 *)*puVar1;
  }
  FUN_0050ae31(&param_2,puVar1);
  return;
}


