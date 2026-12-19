
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/

let source = `
    func f(x) {
      while (1) {
        while (1) {
          if (1) {
            return x
          }
        }
      }
    }

    array(f(1) + f(2), f(3))
`;



source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");

const array = (...items) => items;

const namespace = () => ({})

console.log(source);

console.log(eval(source));
