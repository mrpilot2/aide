# Reads `gh cache list --json id,key,createdAt` and prints "<id> <key>" for
# every cache a newer one of the same family has replaced. A family is a key
# without the part that changes from save to save. Keys outside these
# families, such as Qt's or CodeQL's, are left alone.
def family:
  if test("^ccache-") then
    # hendrikmuhs/ccache-action appends the save time.
    sub("-[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9:.]+Z$"; "")
  elif test("^ctcache-") then
    # static_analyzer.yml appends the run id and attempt.
    sub("-[0-9]+-[0-9]+$"; "")
  elif test("^conan-") then
    # setup_deps appends the Qt version and the compiler and recipe hashes,
    # and prefixes the Conan version.
    sub("^conan-[^-]+-(?<f>.+)-qt[^-]+-[0-9a-f]+-[0-9a-f]+$"; "conan-\(.f)")
  else
    .
  end;

map(. + {family: (.key | family)})
| map(select(.family != .key))
| group_by(.family)[]
| sort_by(.createdAt)
| .[:-1][]
| "\(.id) \(.key)"
