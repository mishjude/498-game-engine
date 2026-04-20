return {
    speed = 2.0,

    OnUpdate = function(self)
    local actor = self.actor

    local dx = 0
    local dy = 0

    if Input.IsKeyDownString("w") then
        dy = dy - 1
    end
    if Input.IsKeyDownString("s") then
        dy = dy + 1
    end
    if Input.IsKeyDownString("a") then
        dx = dx - 1
    end
    if Input.IsKeyDownString("d") then
        dx = dx + 1
    end

      if dx ~= 0 or dy ~= 0 then
        local len = math.sqrt(dx*dx + dy*dy)
        dx = dx / len
        dy = dy / len
    end

    local x = actor:GetX()
    local y = actor:GetY()

    actor:SetPosition(
        x + dx * self.speed,
        y + dy * self.speed
    )
    if Input.IsKeyPressedString("x") then
        if actor.hasAudio then
            AudioDB.Play(actor.audio.clipName, actor.audio.volume, actor.audio.loop)
        end
    end
end
}