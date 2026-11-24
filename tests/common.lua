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

