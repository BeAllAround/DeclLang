
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/


let source = `

    decl a = [[[[[[[[[[[[[[[[[[[[[[[[[[[[[[7]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]
    decl i = 0

    while (i < 30) {
      a = a[0]
      i = i + 1
    }

    a

`;




source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");
source = source.replace(/\blambda\b/gi, "function");

Array.prototype.size = function() {
  return this.length
}

const array = (...items) => {
  Object.defineProperty(items, "push", {
    value: (...v) => Array.prototype.push.apply(items, v)
  });
  return items;
};

const namespace = () => ({})

const hash_table = () => ({})

console.log(source);

console.dir(eval(source), { depth: null });
