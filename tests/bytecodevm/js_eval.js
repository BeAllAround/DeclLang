
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/

let source = `
    decl nodes = array()
    decl index = hash_table()
    decl i = 0

    while (i < 50) {
      decl n = namespace()
      n.id = i
      n.me = n
      n.links = array()
      n.all = nodes
      n.index = index
      n.tag = "node" + "-" + "x"
      n.push_link = n.links.push

      nodes.push(n)
      index[i] = n
      i = i + 1
    }

    i = 0

    while (i < 50) {
      decl n = nodes[i]

      decl j = i + 1
      if (j == 50) {
        j = 0
      }
      n.push_link(nodes[j])

      j = i + 3
      if (j >= 50) {
        j = j - 50
      }
      n.push_link(nodes[j])

      i = i + 1
    }

    index["nodes"] = nodes
    index["self"] = index


    array(
      nodes[0].links[0].links[1].id,
      index[49].links[0].id,
      nodes[48].links[1].links[1].id,
      nodes[10].all[20].index[30].me.id,
      index["self"]["nodes"][7].tag
    )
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
