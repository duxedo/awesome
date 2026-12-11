local jit_loaded, jit = pcall(function() return require('jit') end)

function test_eq(a, b, msg)
    if a ~= b then
        error("Expected \"" .. tostring(a) .. "\" == \"" .. tostring(b) .. "\"", 2)
    end
end

function test_neq(a, b, msg)
    if a == b then
        error("Expected \"" .. tostring(a) .. "\" ~= \"" .. tostring(b) .. "\"", 2)
    end
end

function jit_off()
    if not jit_loaded then
        return
    end
    jit.off()
end
function jit_on()
    if not jit_loaded then
        return
    end
    jit.on()
end
function jit_flush()
    if not jit_loaded then
        return
    end
    jit.flush()
end
