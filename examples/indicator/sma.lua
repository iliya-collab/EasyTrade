local M = {}

M.meta = {
    version     = 1,
    author      = "iliya",
    name        = "SMA",
    outputs     = 1,
    target      = "price",

    period      = 14,
    tf          = "1",
    instrument  = "spot:BTCUSDT",
}

M.meta.description = string.format(
    "SMA(%d) on %s @ %s — simple moving average of close prices over the last %d closed bars.",
                            M.meta.period, M.meta.instrument, M.meta.tf, M.meta.period
)

M.display = {
    lines = { { name = "SMA", color = "#f0b90b" } },
}

-- M.new - конструктор индикатора
function M.new(params)

    local period = params.period or M.meta.period
    local tf = params.tf or M.meta.tf
    local instrument = params.instrument or M.meta.instrument

    if type(period) ~= "number" or period < 1 or period ~= math.floor(period) then
        error("SMA: period must be a positive integer")
    end

    if type(tf) ~= "string" or tf == "" then
        error("SMA: tf must be defined")
    end

    if type(instrument) ~= "string" or instrument == "" then
        error("SMA: instrument must be defined")
    end

    local self = {
        result = nil
    }

    function self:attachSource(series)
        self.source = series
    end

    function self:period()     return period     end
    function self:tf()         return tf         end
    function self:instrument() return instrument end

    function self:attach(series, bars)
        self.series, self.bars = series, bars
    end

    local function smaOfPrice(close)
        if self.bars:size() < period - 1 then
            return nil
        end

        local sum = close
        for shift = 0, period - 2 do
            sum = sum + self.bars:close(shift)
        end

        return sum / period
    end

    local function smaOfSource()
        local sum = 0.0
        for shift = 0, period - 1 do
            if not self.source:valid(0, shift) then
                return nil
            end
                sum = sum + self.source:get(0, shift)
        end

        return sum / period
    end

    local function calc(bar)
        if self.source then
            return smaOfSource()
        end
        return smaOfPrice(bar.close)
    end

    function self:update(bar) self.result = calc(bar) end
    function self:peek(bar)   self.result = calc(bar) end

    function self:ready()  return self.result ~= nil end
    function self:value(i) return self.result end
    function self:reset()  self.result = nil end

    return self
end

return M
