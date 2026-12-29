#ifndef ADVDRV_VARIABLES_H
#define ADVDRV_VARIABLES_H

double GetVariable(int index); // 0x20613de0
void SetVariable(int index, double value); // 0x20613e20
int IsReadOnly(int index); // 0x20613e60

#endif
