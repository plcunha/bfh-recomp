// 0058a94b FUN_0058a94b [[0058a94b, 0058a960]]

void __thiscall FUN_0058a94b(int param_1,char param_2)

{
  byte *pbVar1;
  
  pbVar1 = (byte *)(param_1 + 0x89);
  *pbVar1 = *pbVar1 ^ (param_2 * '\x02' ^ *pbVar1) & 2;
  return;
}


