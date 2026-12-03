#include <iostream>
using namespace std;
int main(){
char *str="FAST";
*(str+2)='X';
cout<<str;
}