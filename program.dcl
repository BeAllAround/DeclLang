decl c = 1


sys.stdout(array(c))


decl arr = array()


decl i = 0


while(i < 10) {

	arr.push(i)
	i = i + 1
}


sys.stdout(arr, array(array(1), array(2), 4))


try {
	c = func_a(1, 3) && 4
	sys.stdout(11111, c)
} catch(e) {
	sys.stdout(666, e)
}

func func_a(a, b) {
	decl i = 3
	while(i < 10) {
		throw i
	}
}

sys.stdout(
	sys.argv || 30
)



decl n = namespace()


n.b = namespace()

// Circular Reference | Reference Counting Problem
// n.b.n = n


// sys.stdout(my_func)

decl i = 0

while(i < 1000000) {
 i = i + 1
}


// try {
// str_func(1)
// } catch(e) {
// }


sys.stdout(to_str(i), to_str(sys.get_clock()))


// sys.stdout(sys.stdout, sys.get_clock)

func str_func(a) {
	return to_str()
}



