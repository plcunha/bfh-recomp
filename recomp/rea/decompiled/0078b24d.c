// 0078b24d FUN_0078b24d [[0078b24d, 0078b260]]

void __thiscall FUN_0078b24d(int param_1,char param_2)

{
  if (param_2 == '\0') {
    *(uint *)(param_1 + 0x40) = *(uint *)(param_1 + 0x40) & 0xfffffffe;
  }
  else {
    *(uint *)(param_1 + 0x40) = *(uint *)(param_1 + 0x40) | 1;
  }
  return;
}


