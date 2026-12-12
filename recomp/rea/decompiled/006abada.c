// 006abada FUN_006abada [[006abada, 006abb0e]]

void __thiscall FUN_006abada(int param_1,int param_2)

{
  undefined4 *puVar1;
  
  puVar1 = (undefined4 *)**(undefined4 **)(param_1 + 200);
  while( true ) {
    if (puVar1 == *(undefined4 **)(param_1 + 200)) {
      FUN_0050ae01(*(undefined4 *)(param_1 + 200),&param_2);
      return;
    }
    if (puVar1[2] == param_2) break;
    puVar1 = (undefined4 *)*puVar1;
  }
  return;
}


