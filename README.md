# asset-viewer

A web mesh viewer and a pull request mesh check, built on
[evogine](https://github.com/Dye-Entertainment/evogine).

- **Viewer**: <https://dye-entertainment.github.io/asset-viewer/>, deployed from `master` with
  GitHub Pages. Open a mesh with `?file=<url>`, the URL box, the file picker, or drag and drop.
- **Mesh check workflow**: a reusable GitHub workflow that checks the `.gltf` / `.glb` files a
  pull request changes and posts one PR comment listing the issues, with a viewer link per file.

## Viewer

The viewer loads the mesh with evogine's fastgltf backend, runs the same checks as
`evogen checkmeshes` (`resource::CheckGltfMeshes`), and lists the issues next to the 3D view.
Click an issue to highlight only its triangles and vertices.

View modes:

| Mode | Shows |
| --- | --- |
| Lit | Shaded with the vertex normals. Back faces are purple, so flipped winding stands out. |
| Normals | World-space normals as colors. |
| Wireframe | Triangle edges, useful for degenerate or stray triangles. |
| UV | `TEXCOORD_0` as a checker pattern. Magenta means the primitive has no UVs. |

Overlays: **Highlight issues** (problem triangles red, problem vertices yellow, corners of problem
triangles orange) and **Normal lines** (one line per vertex along its normal).

URL parameters:

| Parameter | Example | Meaning |
| --- | --- | --- |
| `file` | `?file=https://raw.githubusercontent.com/<owner>/<repo>/<sha>/<path>.glb` | Mesh to load. A `.gltf` may reference `.bin` files next to it. |
| `view` | `view=wireframe` | `lit`, `normals`, `wireframe` or `uv`. |
| `normals` | `normals=1` | Show normal lines. |
| `issue` | `issue=0` | Select one issue (index in the issue list). |

Keys: `1`-`4` view modes, `H` highlight, `N` normal lines, `F` reset camera. Drag to orbit, right
drag or shift drag to pan, wheel to zoom.

Checks come from evogine (`src/shared/resource/mesh_validation_utils.h`). Besides the loader
checks (missing indices, out-of-range indices, NaN values, attribute count mismatches, ...) they
report:

- `inverted_normals`: triangles whose vertex normals point against the triangle's winding.
- `unwelded_vertices`: vertices within 1e-5 of another vertex with the same normal and UV that
  are not shared. Hard edges (different normals) and UV seams (different UVs) are not reported.
- `duplicate_vertices`, `degenerate_triangles`, `unused_vertices`, `missing_normals`,
  `missing_uvs`, `non_unit_normals` and the skinning checks.

Only glTF 2.0 (`.gltf`, `.glb`) is supported. Textures are not loaded.

## Mesh check workflow

The workflow is opt-in: a repository enables it by adding a caller workflow. For example
`.github/workflows/mesh-check.yml` in a game repository:

```yaml
name: Mesh check

on:
  pull_request:
    paths: ["**/*.gltf", "**/*.glb", "**/*.GLTF", "**/*.GLB"]

permissions:
  contents: read
  pull-requests: write

jobs:
  mesh-check:
    uses: Dye-Entertainment/asset-viewer/.github/workflows/mesh-check.yml@master
    with:
      fail-on-issues: false
```

Inputs:

| Input | Default | Meaning |
| --- | --- | --- |
| `strict` | `true` | Count warnings (inverted normals, unwelded vertices, ...) as issues, not only errors. |
| `fail-on-issues` | `false` | Fail the job when issues are found. Otherwise the job only comments. |
| `lfs` | `false` | Check out Git LFS files before checking them. |
| `runs-on` | `ubuntu-latest` | Runner label. The runner needs `bash`, `curl` and `gh`; Node is installed by the workflow. |
| `viewer-url` | `https://dye-entertainment.github.io/asset-viewer/` | Viewer page to link to, with a trailing `/`. |

What it does:

1. Lists the PR's added or modified `.gltf` / `.glb` files through the GitHub API.
2. Downloads `tools/mesh-check.js` and `tools/mesh_check_comment.js` from the viewer's Pages site.
   `mesh-check.js` is the same evogine check code compiled to a single-file Node script, so
   callers need no access to evogine and nothing has to be compiled per PR.
3. Runs `node mesh-check.js [-strict] -o report.json <files>`.
4. Creates one PR comment, or updates the earlier one (found by a hidden marker), with a table
   per file and a link
   `https://dye-entertainment.github.io/asset-viewer/?file=<raw.githubusercontent.com URL at the PR head commit>`.

The tools are fetched from the live Pages site, so callers pinned to `@master` always get the
latest checks.

### Private repositories

The viewer is a public static page: it downloads the mesh in the browser, so it can only open
files that are publicly readable. A `raw.githubusercontent.com` URL of a file in a **private**
repository returns 404 to the page, and there is no safe way to give the page a token.

For private repositories the workflow therefore:

- uploads the changed meshes (and `.bin` files next to changed `.gltf` files) as the
  `mesh-check-files` workflow artifact (kept for 14 days), and
- links the viewer and the workflow run in the comment instead of a direct `?file=` link.

Reviewers download the artifact and open the file in the viewer with **Open file** or drag and
drop. The file is read locally in the browser and is not uploaded anywhere. Public repositories
get direct links.

Files stored in Git LFS: `raw.githubusercontent.com` serves the LFS pointer, not the mesh. With
`lfs: true` the workflow checks out the LFS files and uses the artifact route as for private
repositories.

## Building

Requires clang, cmake >= 3.28, ninja, and for the web build [emsdk](https://emscripten.org)
(`EMSDK` or `~/emsdk`). evogine is a private submodule.

```sh
make submodules   # evogine plus the four evogine submodules the viewer uses
make linux        # native viewer: make run FILE=samples/inverted_cube.gltf
make web          # build-web/asset-viewer.{html,js,wasm}
make mesh-check   # native command line checker: build-mesh-check/mesh-check
make pages        # web viewer + mesh-check.js + samples in ./site
make help
```

`mesh-check` usage: `mesh-check [-o report.json] [-strict] <file or folder>...`. It exits with 1
when it finds errors, or warnings with `-strict`. The report has the same layout as
`evogen checkmeshes -o`.

The sample meshes in `samples/` are generated by `tools/make_samples.py` (`make samples`).

### Pages deployment

`.github/workflows/pages.yml` builds and deploys `./site` on every push to `master`. One-time
setup:

1. Settings, Pages: set the source to **GitHub Actions**.
2. Create an SSH deploy key with read access on `Dye-Entertainment/evogine` and store its private
   key as the `EVOGINE_SSH_KEY` Actions secret of this repository, so the build can fetch the
   private evogine submodule.
