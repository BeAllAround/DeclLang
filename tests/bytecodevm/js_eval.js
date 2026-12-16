
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/

let source = `
    decl first = namespace()
    decl second = namespace()
    first.x = 0
    second.x = 0

    decl obj = first
    obj.x = (obj = second) && 5

    array(first.x, second.x)
`;



source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");

const array = (...items) => items;

const namespace = () => ({})

console.log(source);
console.log(eval(source));
