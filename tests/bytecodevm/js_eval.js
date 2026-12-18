
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/

let source = `
    func boom() { throw 1 }

    decl i = 0

    while (i < 10) {
      try {
        i = i + 1
        array(1, boom())
      } catch(e) {
      }
    }

    i
`;



source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");

const array = (...items) => items;

const namespace = () => ({})

console.log(source);

console.log(eval(source));
