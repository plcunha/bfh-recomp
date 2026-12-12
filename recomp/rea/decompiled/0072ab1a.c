// 0072ab1a FUN_0072ab1a [[0072ab1a, 0072ab4b]]

uint __fastcall FUN_0072ab1a(int *param_1)

{
  uint in_EAX;
  
  if (param_1[0x10] == 0) {
    in_EAX = (**(code **)(*param_1 + 0x98))();
    if ((char)in_EAX != '\0') {
      in_EAX = (**(code **)(param_1[-4] + 0x40))();
      if (((char)in_EAX != '\0') && (in_EAX = param_1[0x14], *(char *)(in_EAX + 0x28) == '\0')) {
        return CONCAT31((int3)(in_EAX >> 8),1);
      }
    }
  }
  return in_EAX & 0xffffff00;
}


