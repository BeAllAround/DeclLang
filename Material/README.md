
## 1. Implicitly-Declared Move Operations (Class Generation)

The compiler automatically generates a public, inline move constructor (T(T&&)) and move assignment operator (T& operator=(T&&)) only if all of the following conditions are met:
- No user-declared copy operations. Neither a copy constructor nor a copy assignment operator is declared.
- No user-declared move operations. Neither a move constructor nor a move assignment operator is declared.
- No user-declared destructor. A custom destructor (~T()) suppresses implicit move generation.
