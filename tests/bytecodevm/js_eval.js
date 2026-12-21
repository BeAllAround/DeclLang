
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/

let source = `
  decl a = array()
  decl i = 0

  while (i < 20000) {
    a = array(a)
    i = i + 1
  }

  a = 0

  7
`;



source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");

const array = (...items) => {
  Object.defineProperty(items, "push", {
    value: (...v) => Array.prototype.push.apply(items, v)
  });
  return items;
};

const namespace = () => ({})

const hash_table = () => ({})

console.log(source);

console.log(eval(source));
