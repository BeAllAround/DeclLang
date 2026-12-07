

import dis


# POP_TOP

# POP_TOP is a Python bytecode instruction that removes (pops) the top-of-stack (TOS) item and discards it.
# This is used for explicitly discarded (handing values) such as func_array(), 1 + 1 - where we don't store those values, and we need cleaning up regardless.
# In theory, we have mark these values as "discarded" from the caller during the recursive conversion of the AST.

def func(a, b, c):

    def func1(a):
        return a;


    func1(a, b, 1, c + b)

    func1(a)

    b = print(a)

    # a + b

    c = a + b

    # a or b or c

    # a and b and c

    return 0


# bytecode = dis.Bytecode(my_func)
# for instr in bytecode: print(instr)

dis.dis(func)



