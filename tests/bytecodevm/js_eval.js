
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/

let source = `
    func add(a, b) { return a + b }
    func mul(a, b) { return a * b }

    decl f = add

    array(f(3, (f = mul) && 4), f(3, 4))
`;



source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");

const array = (...items) => items;

const namespace = () => ({})

console.log(source);
console.log(eval(source));
