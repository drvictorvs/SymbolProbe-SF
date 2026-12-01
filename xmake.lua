set_project("StarfieldSymbolProbe")
set_version("0.1.0")
set_languages("cxx23")

add_rules("mode.debug", "mode.releasedbg", "mode.release")

includes("../commonlibsf")

local plugin_name = "StarfieldSymbolProbe"

target(plugin_name)
    add_deps("CommonLibSF")
    add_rules("commonlibsf.plugin", {
        name = plugin_name,
        author = "drvictorvs",
        description = "Runtime evidence collector for Starfield symbol recovery"
    })
    add_files("src/**.cpp")
    add_headerfiles("include/**.h")
    add_includedirs("include")
    add_defines("NOMINMAX", "WIN32_LEAN_AND_MEAN")
    set_pcxxheader("include/PCH.h")
    set_policy("build.warning", true)

    after_build(function (target)
        local out = path.join(os.projectdir(), "dist", "Data", "SFSE", "Plugins")
        os.mkdir(out)
        os.cp(target:targetfile(), out)
        local pdb = target:symbolfile()
        if pdb and os.isfile(pdb) then
            os.cp(pdb, out)
        end
    end)
