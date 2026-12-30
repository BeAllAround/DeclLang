
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/


let source = `

    decl r = array()
    decl i = 0

    while (i < 10) {
      try {
        if (i == 4) {
          break
        } else if (i == 2) {
          throw i
        }

        r.push(i)
      } catch (e) {
        r.push(100 + e)
      }

      i = i + 1
    }

    r.push(i)
    r


`;




source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");
source = source.replace(/\blambda\b/gi, "function");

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
