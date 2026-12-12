-- La bitácora no se borra ni se edita, ni siquiera entrando directo a la base:
-- lo único permitido es anular una labor (con motivo), y una labor anulada no vuelve atrás.

CREATE OR REPLACE FUNCTION public.proteger_bitacora()
RETURNS trigger
LANGUAGE plpgsql AS $$
BEGIN
    IF TG_OP = 'DELETE' THEN
        RAISE EXCEPTION 'La bitácora no se puede borrar: anule la labor con un motivo.';
    END IF;
    -- solo se permite pasar de vigente a anulada, sin tocar lo que se registró
    IF OLD.anulada OR NOT NEW.anulada
       OR NEW.parcela_id IS DISTINCT FROM OLD.parcela_id OR NEW.usuario_id IS DISTINCT FROM OLD.usuario_id
       OR NEW.tipo IS DISTINCT FROM OLD.tipo OR NEW.fecha IS DISTINCT FROM OLD.fecha
       OR NEW.producto IS DISTINCT FROM OLD.producto OR NEW.cantidad IS DISTINCT FROM OLD.cantidad
       OR NEW.unidad IS DISTINCT FROM OLD.unidad OR NEW.descripcion IS DISTINCT FROM OLD.descripcion
       OR NEW.fecha_registro IS DISTINCT FROM OLD.fecha_registro THEN
        RAISE EXCEPTION 'La bitácora no se puede modificar: solo se permite anular una labor vigente.';
    END IF;
    RETURN NEW;
END $$;

DROP TRIGGER IF EXISTS bitacora_inalterable ON public.actividades_parcela;
CREATE TRIGGER bitacora_inalterable
    BEFORE UPDATE OR DELETE ON public.actividades_parcela
    FOR EACH ROW EXECUTE FUNCTION public.proteger_bitacora();
